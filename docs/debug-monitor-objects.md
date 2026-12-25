# The game's objects

All 2561 objects, by world and screen, for the prompts of the [debug monitor](debug-monitor.md#objects). Written by `tools/debug_lists.py` from the game's index files; do not edit.

- **Id** is hexadecimal: type it at Display Object and Display Object Name.
- **Decimal** is the same number for Load Object, which reads decimal numbers.
- **Designers' note** is the comment in the game's file. Flag objects keep their value in the state (`Obj_state`).

- [World 0 (`00`): Crew and carried items](#world-0)
- [World 2 (`02`): Allanor (Brinus Zeta III)](#world-2)
- [World 3 (`03`): Morassia (Euterpe Epsilon II)](#world-3)
- [World 4 (`04`): Mertens Orbital Station (Cymkoe IV)](#world-4)
- [World 5 (`05`): Frigis (Shonoisho Epsilon VI)](#world-5)
- [World 6 (`06`): Unity Device](#world-6)
- [World 7 (`07`): Horst III](#world-7)
- [World 16 (`10`): Space combat: one screen for each battle](#world-16)
- [World 95 (`5f`): USS Enterprise](#world-95)

<a id="world-0"></a>

## World 0 (`00`): Crew and carried items

### Screen 0 (screen 0, `0000`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `000000` | 0 | Picard |  |
| `000001` | 1 | Riker |  |
| `000002` | 2 | Data |  |
| `000003` | 3 | Troi |  |
| `000004` | 4 | Worf |  |
| `000005` | 5 | Crusher |  |
| `000006` | 6 | La Forge |  |
| `000007` | 7 | Carlstrom |  |
| `000008` | 8 | Butler |  |
| `000009` | 9 | Computer Voice |  |

### Screen 112 (screen 112, `0070`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `007000` | 28672 | med tricorder |  |
| `007001` | 28673 | tricorder |  |
| `007002` | 28674 | communicator |  |
| `007003` | 28675 | phaser |  |
| `007004` | 28676 | med kit |  |

<a id="world-2"></a>

## World 2 (`02`): Allanor (Brinus Zeta III)

### Arrival zone (screen 1, `0201`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `020100` | 131328 | alloy seal | weld2 167 |
| `020101` | 131329 | alien device | sniffer bitmap 10 |
| `020102` | 131330 | alien device | sniffer bitmap 11 |
| `020103` | 131331 | scanner | Scanner bitmap 21 |
| `020104` | 131332 | door | Blocked door. |
| `020105` | 131333 | door | Bitmap 17 rad door |
| `020106` | 131334 | door | Bitmap 12 storage compartment. state 0 = never opened, 1 = open, 2 = closed. |
| `020107` | 131335 | TS-Grille |  |
| `020108` | 131336 | ventilation duct |  |
| `020109` | 131337 | alloy seal | weld3 168 |
| `02010a` | 131338 | ventilation duct |  |
| `02010b` | 131339 | TS-Doorway |  |
| `02010c` | 131340 | isolinear rod |  |
| `02010d` | 131341 | TS-Door 3 |  |
| `02010e` | 131342 | schedule |  |
| `02010f` | 131343 | TS-Door 2,6,Pit |  |
| `020110` | 131344 | TS-Door 1 |  |
| `020111` | 131345 | drone | Disabled Robot 71 Old coords:275,269/52,45 |
| `020112` | 131346 | rod programmer |  |
| `020113` | 131347 | mask |  |
| `020114` | 131348 | arrival comments | Timer also sets "Failure" Trigger for Universe. |
| `020115` | 131349 | stairs |  |
| `020116` | 131350 | ashes |  |
| `020117` | 131351 | TS-E.Dev 2 |  |
| `020118` | 131352 | drone | Robot bitmap 71 |
| `020119` | 131353 | drone | Robot bitmap 71 |
| `02011a` | 131354 | duct target |  |
| `02011b` | 131355 | door | Bitmap 17 |
| `02011c` | 131356 | foreign object | Bitmap 72 |
| `02011d` | 131357 | Chocrane field TS |  |
| `02011e` | 131358 | drone | Robot bitmap 71 |
| `02011f` | 131359 | TS-Schedule |  |
| `020120` | 131360 | magic wand |  |
| `020121` | 131361 | alloy seal | weld1 166 |
| `020122` | 131362 | pipe | Bitmap 13, pipe |
| `020123` | 131363 | pipe | Bitmap 14, pipe |
| `020124` | 131364 | magma | Bitmap 19, magma |
| `020125` | 131365 | magma | Bitmap 20, magma |
| `020126` | 131366 | killer |  |
| `020127` | 131367 | 1-3 AS | If Away Team has left rod on ship after opening Big Door, the door is closed and the drones are reset. |
| `020128` | 131368 | Sudden realization |  |
| `020129` | 131369 | Drone is hostile |  |
| `02012a` | 131370 | logic inhibitor | Inventory version |
| `02012b` | 131371 | hazard reaction | 0 = Picard, etc... |
| `02012c` | 131372 | Checker |  |
| `02012d` | 131373 | ashes |  |
| `02012e` | 131374 | Can't move it |  |
| `02012f` | 131375 | Robo-ts |  |
| `020130` | 131376 | Can move it |  |
| `020131` | 131377 | killer states |  |
| `020132` | 131378 | logic inhibitor | Inventory version |
| `020133` | 131379 | Start-up | If 5f0322 (admin finished) = 0, activates t23 (admin not finished. |
| `020134` | 131380 | Advice checker |  |
| `020135` | 131381 | Tricordered Chart |  |
| `020136` | 131382 | Didn't trcrdr chart |  |
| `020137` | 131383 | Drone active |  |
| `020138` | 131384 | Vent duct open |  |
| `020139` | 131385 | Grille examined |  |
| `02013a` | 131386 | Computer results |  |
| `02013b` | 131387 | Magic Wand |  |

### Water room (screen 3, `0203`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `020300` | 131840 | ventilation duct |  |
| `020301` | 131841 | TS-Left |  |
| `020302` | 131842 |  |  |
| `020303` | 131843 | display panels |  |
| `020304` | 131844 |  |  |
| `020305` | 131845 | passage |  |
| `020306` | 131846 | TS-Lower Right |  |
| `020307` | 131847 | pipe |  |
| `020308` | 131848 | TS-Pipe |  |
| `020309` | 131849 |  |  |
| `02030a` | 131850 |  |  |
| `02030b` | 131851 | window |  |
| `02030c` | 131852 | TS-window |  |
| `02030d` | 131853 | TS-Computer |  |
| `02030e` | 131854 | Geordi's opinion |  |
| `02030f` | 131855 |  |  |
| `020310` | 131856 |  |  |
| `020311` | 131857 | cavern |  |
| `020312` | 131858 | Mask 1 (268) |  |
| `020313` | 131859 | Mask 2 (269) |  |
| `020314` | 131860 | Mask 3 (274) |  |
| `020315` | 131861 | Mask 4 (277) |  |
| `020316` | 131862 | Walker |  |
| `020317` | 131863 | AS-Left |  |

### Maintenance area (screen 4, `0204`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `020400` | 132096 | walkway |  |
| `020401` | 132097 | TS-Left |  |
| `020402` | 132098 | door |  |
| `020403` | 132099 | TS-Big Door |  |
| `020404` | 132100 | sheet of metal |  |
| `020405` | 132101 | wire loop |  |
| `020406` | 132102 | AS-Left |  |
| `020407` | 132103 | platform |  |
| `020408` | 132104 | TS-Upper left |  |
| `020409` | 132105 | mask 1 |  |
| `02040a` | 132106 | Open-TS |  |
| `02040b` | 132107 | drone |  |
| `02040c` | 132108 | drone | waiting bot. |
| `02040d` | 132109 | repair point TS | Where the little drone stands to get repaired. |
| `02040e` | 132110 | 4-3-4 AS |  |
| `02040f` | 132111 | Robo start timer |  |
| `020410` | 132112 | small drone |  |
| `020411` | 132113 | drone | state 0 = not working. State 1 = working. |
| `020412` | 132114 | Exit results | Contains exit results which put the drones in their proper places for the player's NEXT visit to this screen. |
| `020413` | 132115 | repair loop timer |  |
| `020414` | 132116 | hover loop timer |  |
| `020416` | 132118 | working drone |  |
| `020417` | 132119 | wait loop timer |  |
| `020418` | 132120 | AS-Big Door |  |
| `020419` | 132121 | Pulse kludge flag | This object contains a flag indicating whether the player has learned how to turn the drones on and off. State 0 = doesn't know. State 1 = knows. |

### Big Door (screen 5, `0205`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `020500` | 132352 | chamber |  |
| `020501` | 132353 | TS-chamber |  |
| `020502` | 132354 | door | old width,height= 224,232 |
| `020503` | 132355 | Advice flag | 0 means advice 10 hasn't been set, 1 means it has. |
| `020504` | 132356 | door | old width,height= 224,232 0 = closed 1 = Open |
| `020505` | 132357 | TS-Big Doorway |  |
| `020506` | 132358 | door | Door Circuits |
| `020507` | 132359 | logic inhibitor |  |
| `020508` | 132360 | grate | background animation, bitmap 213 |
| `020509` | 132361 | alien device |  |
| `02050a` | 132362 | drone | State 1 = on. State 0 = off. |
| `02050b` | 132363 | Open-TS |  |
| `02050c` | 132364 | Close-TS |  |
| `02050d` | 132365 | Exit results |  |
| `02050e` | 132366 | Drone Control | 1 = drone moving 2 = drone stopped |
| `02050f` | 132367 | Wait-TS |  |
| `020510` | 132368 | sheet of metal | Used on detector. |
| `020511` | 132369 | TS-sheet/detector |  |
| `020512` | 132370 | Rock mask |  |
| `020513` | 132371 | Hole in casing |  |

### Robot charger (screen 6, `0206`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `020600` | 132608 | passage | State of this object determines whther robots will come. |
| `020601` | 132609 | TS-Left passag |  |
| `020602` | 132610 | opening |  |
| `020603` | 132611 | Ts-opening to right |  |
| `020604` | 132612 | drone | Bitmap 134 |
| `020605` | 132613 | exit - ts |  |
| `020606` | 132614 | Revelation |  |
| `020607` | 132615 | warning flag |  |
| `020608` | 132616 | Shocker-AS |  |
| `020609` | 132617 | charge - ts |  |
| `02060a` | 132618 | capacitor | Holds capacitor looks for before its purpose is known. |
| `02060b` | 132619 | startit timer |  |
| `02060c` | 132620 | display panel |  |
| `02060d` | 132621 | capacitor | The real thing. |
| `02060e` | 132622 | TS-Control Panel |  |
| `02060f` | 132623 | display panel | Non-functioning version. |
| `020610` | 132624 | Jacob's Ladder |  |
| `020611` | 132625 | panel explosion |  |
| `020612` | 132626 | blocker as |  |
| `020613` | 132627 | drone |  |
| `020614` | 132628 | floor panel | bitmap 214 |
| `020615` | 132629 | display panel | Control panel holding looks before any use. |
| `020616` | 132630 | opening |  |
| `020617` | 132631 | display panel | Control panel holding looks after first look. |
| `020618` | 132632 | drone | moving drone. |
| `020619` | 132633 | dead ensign |  |
| `02061a` | 132634 | alien | Optimator One |
| `02061b` | 132635 | alien | Optimator Two |
| `02061c` | 132636 | TS-Floor panel |  |
| `02061d` | 132637 | Aliens activatetimr |  |
| `02061e` | 132638 | Opt 1 TS |  |
| `02061f` | 132639 | Opt 2 TS |  |
| `020620` | 132640 | Advice | Also has "no phaser" advice. |
| `020621` | 132641 | Back mask (1) |  |
| `020622` | 132642 | Rock mask (2) |  |
| `020623` | 132643 | Shocked reaction | 0 = Picard, etc... |

### Chodak meeting (screen 7, `0207`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `020700` | 132864 | charging station |  |
| `020701` | 132865 | TS-Door to Corridor | 3 = don't ignore me. 1 = wrong way (first time), 2 = wrong way (2nd time). 0 = normal |
| `020702` | 132866 | passage |  |
| `020703` | 132867 | TS-Right Passage | During friendly lead through, adds optimators to away team and sets up screen 8 objects. The condition for this is state 1 or 2. 0 = normal. 3 = don't ignore me. |
| `020704` | 132868 | alien |  |
| `020705` | 132869 | alien | Optimator One |
| `020706` | 132870 | alien |  |
| `020707` | 132871 | chodalite | chodalite tube background animation. |
| `020708` | 132872 | away team all stund |  |
| `020709` | 132873 | off opt 2 ts |  |
| `02070a` | 132874 | off opt 1 ts |  |
| `02070b` | 132875 | Aargh set cho index |  |
| `02070c` | 132876 | pole mask |  |
| `02070d` | 132877 | Chodak exit |  |
| `02070e` | 132878 | Firefight |  |
| `02070f` | 132879 | Hose N Go |  |
| `020710` | 132880 | Chodak master |  |
| `020711` | 132881 | Optimator looks |  |
| `020712` | 132882 | Hello |  |
| `020713` | 132883 | Rod taken | 0 = Rod not taken, 1 = rod taken. |

### Transporter room (screen 8, `0208`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `020800` | 133120 | door |  |
| `020801` | 133121 | TS-Door |  |
| `020802` | 133122 | transporter |  |
| `020803` | 133123 | TS-Transporter |  |
| `020804` | 133124 | Chodak master |  |
| `020805` | 133125 | interrupt |  |
| `020806` | 133126 | alien device |  |
| `020807` | 133127 | panel | no touch panel |
| `020808` | 133128 | transporter mask |  |
| `020809` | 133129 | Beam AS |  |
| `02080a` | 133130 | friendly lead thr |  |
| `02080b` | 133131 | panel |  |
| `02080c` | 133132 | Ts-panel |  |
| `02080e` | 133134 | panel |  |
| `02080f` | 133135 | arches |  |
| `020810` | 133136 | Optimator One | Optimator One |
| `020811` | 133137 | Optimator Two |  |
| `020812` | 133138 | 8-d | Chodak beam out. |
| `020813` | 133139 | PEOPLE MOVER |  |
| `020814` | 133140 | AS-start beam out |  |
| `020815` | 133141 | AS-panel char beam |  |
| `020816` | 133142 | Timer: energize-8 |  |
| `020817` | 133143 | Endgame |  |
| `020818` | 133144 | 14-8 |  |
| `020819` | 133145 | Where's so'n'so | state 0 = picard, etc... state 9 = reset. |

### Hallway (screen 9, `0209`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `020900` | 133376 | right |  |
| `020901` | 133377 | TS-Higher right |  |
| `020902` | 133378 | right |  |
| `020903` | 133379 | TS-Lower right |  |
| `020904` | 133380 | hall |  |
| `020905` | 133381 | TS-Hall to Trans. |  |
| `020906` | 133382 | phaser beamer |  |
| `020907` | 133383 | Chodak master |  |
| `020908` | 133384 | Optimator One | Optimator One |
| `020909` | 133385 | Optimator Two |  |
| `02090a` | 133386 | friendly lead thr |  |
| `02090b` | 133387 | incredible |  |
| `02090c` | 133388 | amb | ambient animation 1 |
| `02090d` | 133389 | amb | ambient animation 2 |
| `02090e` | 133390 | amb | ambient animation 3 |
| `02090f` | 133391 | amb | ambient animation 4 |
| `020910` | 133392 | mask 1 |  |
| `020911` | 133393 | mask 2 |  |
| `020912` | 133394 | oops |  |
| `020913` | 133395 | reprimand |  |
| `020914` | 133396 | death scene |  |
| `020915` | 133397 | On we go timer |  |
| `020916` | 133398 | facer-ts |  |
| `020917` | 133399 | pole mask |  |

### Security chamber (screen 10, `020a`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `020a00` | 133632 | left |  |
| `020a01` | 133633 | TS-highr left |  |
| `020a02` | 133634 | left |  |
| `020a03` | 133635 | TS-lower left |  |
| `020a04` | 133636 | door |  |
| `020a05` | 133637 | TS-Door |  |
| `020a06` | 133638 | lens |  |
| `020a07` | 133639 | light | Shooting with phaser sets state to 0 (disabled). Timer sets state back to 1 (enabled). |
| `020a08` | 133640 | light | Shooting with phaser sets state to 0 (disabled). Timer sets state back to 1 (enabled). |
| `020a09` | 133641 | light | Shooting with phaser sets state to 0 (disabled). Timer sets state back to 1 (enabled). |
| `020a0a` | 133642 | E-AS |  |
| `020a0b` | 133643 | F-AS |  |
| `020a0c` | 133644 | G-AS |  |
| `020a0d` | 133645 | A-AS |  |
| `020a0e` | 133646 | B-AS |  |
| `020a0f` | 133647 | C-AS |  |
| `020a10` | 133648 | D-AS |  |
| `020a11` | 133649 | mask 2 |  |
| `020a12` | 133650 | active gun |  |
| `020a13` | 133651 | sensors unknown |  |
| `020a14` | 133652 | sensor disabled |  |
| `020a15` | 133653 | gun inactive |  |
| `020a16` | 133654 | sensors active |  |
| `020a17` | 133655 | Chodak shell |  |
| `020a18` | 133656 | mask 1 |  |
| `020a19` | 133657 | shell fragment | screen version |
| `020a1a` | 133658 | dummy |  |
| `020a1b` | 133659 | shell fragment | inventory version 0 = not jury-riggable, 1 = jury riggable. |
| `020a1c` | 133660 | Tuned | 0= not tuned 1= tuned |
| `020a1d` | 133661 | sensors ID'ed | 0 = not ID'd 1 = ID'd |
| `020a1e` | 133662 | System ON/OFF | 0 = OFF, 1 = ON |
| `020a1f` | 133663 | Reactivator | state 1 allows advice 44 to be turned on on screen exit. |
| `020a29` | 133673 | Injury |  |
| `020a2a` | 133674 | Start-up | 0 = first entry, 1 = second entry. |
| `020a2b` | 133675 | Shell - ts |  |
| `020a2c` | 133676 | phaser | screen version |

### Hall of Records (screen 11, `020b`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `020b00` | 133888 | TS-Obelisk |  |
| `020b01` | 133889 |  | Bitmap was 540 |
| `020b02` | 133890 | TS-door |  |
| `020b03` | 133891 | stairs |  |
| `020b04` | 133892 | TS-Stairs |  |
| `020b05` | 133893 | stairs |  |
| `020b06` | 133894 | TS-Mid stairs |  |
| `020b07` | 133895 | stairs |  |
| `020b08` | 133896 | TS-Bottom stairs |  |
| `020b09` | 133897 | terrace |  |
| `020b0a` | 133898 | TS-Upper Terrace |  |
| `020b0b` | 133899 | terrace | Doorway mask w2s11mk3 |
| `020b0c` | 133900 | TS-Lower Terrace |  |
| `020b0d` | 133901 | obelisk |  |
| `020b0e` | 133902 | Injury |  |
| `020b0f` | 133903 | Admiral Brodnack |  |
| `020b10` | 133904 | Optimator One | Optimator One |
| `020b11` | 133905 | dead Optimator |  |
| `020b12` | 133906 | friendly lead thr |  |
| `020b13` | 133907 | TS-dead optimator |  |
| `020b14` | 133908 | stimulant |  |
| `020b15` | 133909 | tube |  |
| `020b16` | 133910 | Ambient |  |
| `020b17` | 133911 | mask 1 -low stairs | bottom of stairs. |
| `020b18` | 133912 | mask 2 - top stairs | Top of stairs |
| `020b19` | 133913 | dead Optimator | Optimator is alive. |
| `020b1a` | 133914 | unconscious Opt |  |
| `020b1b` | 133915 | Optimator |  |
| `020b1c` | 133916 | security panel |  |
| `020b1d` | 133917 | Chodak exit timer | Starts panel conversation. |
| `020b1e` | 133918 | TS - One's exit | Changes some advice too. |
| `020b1f` | 133919 | Ts - Deact Chodak |  |
| `020b20` | 133920 | 911-TS |  |
| `020b21` | 133921 | Exit advice | Activates phaser on A if player can't heal optimator. Also sets advice for remaining screens. |

### Main computer (screen 12, `020c`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `020c00` | 134144 | AS-To screen B |  |
| `020c01` | 134145 | obelisk |  |
| `020c02` | 134146 | TS-Obelisk |  |
| `020c03` | 134147 | door |  |
| `020c04` | 134148 | TS-Door |  |
| `020c05` | 134149 | pedestal |  |
| `020c06` | 134150 | Chodak master |  |
| `020c07` | 134151 | Optimator One |  |
| `020c08` | 134152 | Optimator Two |  |
| `020c09` | 134153 | Chod have been here | State 0 = Chodak have already been here. State 1 = Chodak are lurking in the corners. State 2 = Chodak lead the away team here. State 3 = The Chodak took the away team prisoner. |
| `020c0a` | 134154 | screen |  |
| `020c0b` | 134155 | Lead |  |
| `020c0c` | 134156 | Opt 2 exit - TS |  |
| `020c0d` | 134157 | pedestal |  |
| `020c0e` | 134158 | do it or die. |  |
| `020c0f` | 134159 | ts - pedestal |  |
| `020c10` | 134160 | Opt one exit - TS |  |
| `020c11` | 134161 | Deact chod on B |  |
| `020c12` | 134162 | Brodnack exit - TS |  |
| `020c13` | 134163 | Followed |  |
| `020c14` | 134164 | ts - Followed |  |
| `020c15` | 134165 | Prisoners |  |
| `020c16` | 134166 | ts - Prisoners |  |
| `020c17` | 134167 | Execution |  |
| `020c18` | 134168 | ts - Execution |  |
| `020c19` | 134169 | They took the rod. |  |
| `020c1a` | 134170 |  | Exit. |
| `020c1b` | 134171 | Injury |  |

### Transporter room (screen 13, `020d`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `020d00` | 134400 | archways |  |
| `020d01` | 134401 | TS-archways |  |
| `020d02` | 134402 | panel |  |
| `020d03` | 134403 | TS-panel |  |
| `020d04` | 134404 | Chodak master |  |
| `020d05` | 134405 | Optimator One | Optimator One |
| `020d06` | 134406 | Optimator Two |  |
| `020d07` | 134407 | leading THROUGH |  |
| `020d08` | 134408 | 8-d |  |
| `020d09` | 134409 | Timer: energize-D |  |
| `020d0a` | 134410 | AS-panel char beam |  |
| `020d0b` | 134411 | 14-d |  |
| `020d0c` | 134412 | Where's so'n'so | state 0 = picard, etc... state 9 = reset. |
| `020d0d` | 134413 | Endgame |  |
| `020d0e` | 134414 | Deact Chodak on 7 | Also turns Follow leader on. |
| `020d0f` | 134415 | transporter |  |

### Extra Security room (screen 14, `020e`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `020e00` | 134656 | gun |  |
| `020e01` | 134657 | gun sensor 3 |  |
| `020e02` | 134658 | gun sensor 1 |  |
| `020e03` | 134659 | gun sensor 2 |  |
| `020e04` | 134660 | Optimator Two | Optimator Two |
| `020e05` | 134661 | TS1 | contains items which need to be altered on real security room. |
| `020e06` | 134662 | TS2 |  |
| `020e07` | 134663 | TS3 |  |
| `020e08` | 134664 | death crawl |  |
| `020e09` | 134665 | One's exit -ts |  |
| `020e0a` | 134666 | Chodak master |  |
| `020e0b` | 134667 | Optimator One | Optimator One |
| `020e0c` | 134668 | Change screens |  |
| `020e0d` | 134669 | mask 2 |  |

### Primus 1 (screen 15, `020f`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `020f00` | 134912 | screen |  |
| `020f01` | 134913 | isolinear rod | programmed version |
| `020f02` | 134914 | Primus 1 |  |
| `020f03` | 134915 | Brodnack |  |
| `020f04` | 134916 | port |  |
| `020f05` | 134917 | panel | Top Exit screen |
| `020f06` | 134918 | hole |  |
| `020f07` | 134919 | Play movie |  |
| `020f08` | 134920 | Post Brodnack start |  |
| `020f09` | 134921 | View |  |
| `020f0a` | 134922 | The Unity Device |  |
| `020f0b` | 134923 | Exhibit #227 |  |
| `020f0c` | 134924 | Final message |  |
| `020f0d` | 134925 | Communique #763-r |  |
| `020f0e` | 134926 | Cancel |  |
| `020f0f` | 134927 | isolinear rod |  |
| `020f10` | 134928 | Followed |  |
| `020f11` | 134929 | Lead |  |
| `020f12` | 134930 | Prisoners |  |
| `020f13` | 134931 | Chart 45-NX-D |  |
| `020f14` | 134932 | file erased |  |
| `020f15` | 134933 | panel | Left Exit screen |
| `020f16` | 134934 | panel | Right Exit screen |
| `020f17` | 134935 | panel | Bottom Exit screen |
| `020f18` | 134936 | That's odd. |  |
| `020f19` | 134937 | star chart | 1 = copied, 0 = erased |

### Maint. terminal (screen 16, `0210`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `021000` | 135168 | System Log |  |
| `021001` | 135169 | Access Database | 0 = never selected 1 = selected |
| `021002` | 135170 | Initialize System | 0 = never selected 1 = selected |
| `021003` | 135171 | Exit |  |
| `021004` | 135172 | Ok |  |
| `021005` | 135173 | screen |  |
| `021006` | 135174 | isolinear rod | unpgmd |
| `021007` | 135175 | Dispatch Drone |  |
| `021008` | 135176 | Activate Facility | 0 = never selected 1 = selected |
| `021009` | 135177 | More |  |
| `02100a` | 135178 | Done |  |
| `02100b` | 135179 | accessing | 0 = Interrupt/ok, 1 = Dispatch/Exit, 2 = Main Menu |
| `02100c` | 135180 | initialize |  |
| `02100d` | 135181 | isolinear rod | programmed version. |
| `02100e` | 135182 | Ok | Ok 2 (initialize) |
| `02100f` | 135183 | hole |  |
| `021010` | 135184 | panel |  |
| `021011` | 135185 | Advice switch | 0 enables advice 1 disables all advice except -2 |
| `021012` | 135186 | panel | Top exit |
| `021013` | 135187 | panel | Bottom exit |
| `021014` | 135188 | panel | Left exit |
| `021015` | 135189 | panel | Right exit |
| `021016` | 135190 | port |  |

### Transporter panel (screen 17, `0211`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `021100` | 135424 | button | Energize - D |
| `021101` | 135425 | TS-no walking |  |
| `021102` | 135426 | bar gauge | Timer |
| `021103` | 135427 | button |  |
| `021104` | 135428 | button |  |
| `021105` | 135429 | button |  |
| `021106` | 135430 | button |  |
| `021107` | 135431 | button |  |
| `021108` | 135432 | button |  |
| `021109` | 135433 | transporter |  |
| `02110a` | 135434 | panel | Left exit |
| `02110b` | 135435 | panel | Right exit |
| `02110c` | 135436 | panel |  |
| `02110d` | 135437 | display screen |  |
| `02110e` | 135438 | button redirect 1 |  |
| `02110f` | 135439 | button redirect 2 |  |
| `021110` | 135440 | button | Energize 8 |
| `021111` | 135441 | router failure 8 |  |
| `021112` | 135442 | Printer-8 |  |
| `021113` | 135443 | panel | Bottom exit |
| `021114` | 135444 | router failure D |  |
| `021115` | 135445 | Printer-D |  |
| `021116` | 135446 | Endgame |  |

### Security panel (screen 18, `0212`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `021200` | 135680 | button looks |  |
| `021201` | 135681 | screen | 0 = code not given, 2 = code possessed, 4 = code said. |
| `021202` | 135682 | security rod |  |
| `021203` | 135683 | diagram |  |
| `021204` | 135684 | sc1 |  |
| `021205` | 135685 | sc2 |  |
| `021206` | 135686 | sc3 |  |
| `021207` | 135687 | sc4 |  |
| `021208` | 135688 | sc5 |  |
| `021209` | 135689 | sc6 |  |
| `02120a` | 135690 | security rod | inventory version |
| `02120b` | 135691 | hole |  |
| `02120c` | 135692 | isolinear rod | unprgmd |
| `02120d` | 135693 | button | button 1 |
| `02120e` | 135694 | button | button 1 |
| `02120f` | 135695 | button | This button actually turns off the system. |
| `021210` | 135696 | button | button 1 |
| `021211` | 135697 | button | button 1 state 0 = security systems on. state 1 = security systems off. |
| `021212` | 135698 | button | button 1 |
| `021213` | 135699 | TEST |  |
| `021214` | 135700 | port |  |
| `021215` | 135701 | isolinear rod | programmed version. |
| `021216` | 135702 | Deactivate map |  |
| `021217` | 135703 | panel | Top |
| `021218` | 135704 | panel | Left |
| `021219` | 135705 | panel | Right |
| `02121a` | 135706 | panel | Bottom |
| `02121b` | 135707 | panel |  |

### Charger control (screen 19, `0213`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `021300` | 135936 | screen | bitmap 210 |
| `021301` | 135937 | port |  |
| `021302` | 135938 | isolinear rod | programmed version. |
| `021303` | 135939 | isolinear rod | Unprogrammed |
| `021304` | 135940 | POWER OFF | charge |
| `021305` | 135941 | STATION OFFLINE | robots |
| `021306` | 135942 | hole |  |
| `021307` | 135943 | panel | Top exit |
| `021308` | 135944 | panel | Bottom exit |
| `021309` | 135945 | panel | Left exit |
| `02130a` | 135946 | panel | Right exit |
| `02130b` | 135947 | panel |  |

### Ocular inhibitor (screen 20, `0214`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `021400` | 136192 |  | timer sets up some things for prisoner path. |
| `021401` | 136193 | event timer |  |
| `021402` | 136194 | Brodnack |  |
| `021403` | 136195 | Optimator One |  |
| `021404` | 136196 | Optimator Two |  |
| `021405` | 136197 | Death sounds |  |
| `021406` | 136198 | Footsteps |  |

<a id="world-3"></a>

## World 3 (`03`): Morassia (Euterpe Epsilon II)

### Left Pathways (screen 1, `0301`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `030100` | 196864 | fruit | USE WITH 3011E (ATOL TREE MONKEY). LOOK and GET change 3011E bitmap 2 and sets 3011E timer to 30. |
| `030101` | 196865 | TS for Constable |  |
| `030102` | 196866 | Constable's office |  |
| `030103` | 196867 | canyon biotope | This canyon biotope has no force field. |
| `030104` | 196868 | TS for CANYON PATH |  |
| `030105` | 196869 | TS for CROSSROADS | Transition square for 3011F. |
| `030106` | 196870 | crossroads | The team finds a force field blocking their progress. @0,0,70-3/7 inactivates 30106 and activates crossroads 3011F. |
| `030107` | 196871 | laboratory | The team finds a force field blocking their progress. @0,0,70-3/7 inactivates 30107 and activates crossroads 30109. |
| `030108` | 196872 | TS FOR LAB BLOCK | Transition square for 30107. |
| `030109` | 196873 | laboratory |  |
| `03010a` | 196874 | ANIMAL CONTROL TIMR |  |
| `03010b` | 196875 | TS for LABORATORY |  |
| `03010d` | 196877 | mountains | Setting only. |
| `03010e` | 196878 | TS for CROSSBLOCK | Transition square for 30106. |
| `03010f` | 196879 | atol tree | Atmosphere only. |
| `030111` | 196881 | ticulpus snake | 3011E atol tree monkey get result triggers 30111 timer result. 30111 Timer commands 30113 tree get 30113 tree, deactivate 30111. |
| `030113` | 196883 | atol tree | 30111 ticulpus snake timer result activates 30113 TIMER result=12. TIMER result activates 30111 snake, resets 30111 timer=8. |
| `030114` | 196884 | atol tree | Tree with atol monkey, NOT. |
| `030118` | 196888 | MASK1 |  |
| `030119` | 196889 | MASK2 |  |
| `03011a` | 196890 | MASK3 |  |
| `03011b` | 196891 | akire flock |  |
| `03011c` | 196892 | luginumo jellybird |  |
| `03011e` | 196894 | atol tree monkey | Settings 3011E get 3011E. Get result resets 3011E timer 10 seconds. Timer 3011E bitmap 1. Change screen start-up 3011E use 3011E.Use result 3011E timer to 0. USE #2: Use with 30100 fruit. Deactivate 30100, change 3011E bitmap=3, reset 30114 atol tree timer=10 |
| `03011f` | 196895 | crossroads | This crossroad has no force field. @0,0,70-3/7 renders this active. |
| `030120` | 196896 | leaf |  |
| `030121` | 196897 | TS for CANYONBLOCK |  |
| `030122` | 196898 | vine |  |
| `030123` | 196899 | canyon biotope | The team finds a force field blocking their progress. @0,0,70-3/7 inactivates 30123 and activates canyon biotope 30103. |
| `030124` | 196900 | MASK-HOLE |  |
| `030125` | 196901 | atol tree | Generic atol tree look and how close... |

### Right Pathways (screen 2, `0302`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `030200` | 197120 | crossroads |  |
| `030201` | 197121 | DEER TRIGGER |  |
| `030202` | 197122 | TS FOR CROSSROADS |  |
| `030203` | 197123 | WORM TRIGGER |  |
| `030204` | 197124 | Constable's office | Takes player to screen three. |
| `030205` | 197125 | TS for Constable |  |
| `030206` | 197126 | bogforest biotope |  |
| `030207` | 197127 | TS for SWAMP-FOREST |  |
| `030208` | 197128 | marine biotope |  |
| `030209` | 197129 | TS for Aquatics |  |
| `03020a` | 197130 | quarantine shelter |  |
| `03020b` | 197131 | TSacclimation shelt |  |
| `03020c` | 197132 | shuttle dock |  |
| `03020d` | 197133 | TS for SHUTTLE BAY |  |
| `03020e` | 197134 | MASK1 |  |
| `03020f` | 197135 | MASK2-HOLE IN TREE |  |
| `030210` | 197136 | MASK3 |  |
| `030211` | 197137 | MASK4 |  |
| `030212` | 197138 | mountains | Atmosphere only. |
| `030213` | 197139 | MASK- RIGHT BRANCH |  |
| `030214` | 197140 | outlying territory |  |
| `030215` | 197141 | atol tree | In Settings, 30215 get 30215. Get result is Deactivates 3021A deer, resets 30215 timer 48. Timer result activates 3021A, resets 30215 timer to 0, Command 30215 get 30215. GET #2: If 30602, 30612, 3070F in inventory, scr 2,16,25. |
| `030216` | 197142 | MASK5: mid railing |  |
| `030217` | 197143 | MASK6: left railing |  |
| `030218` | 197144 | atol tree | Atmosphere only. |
| `03021a` | 197146 | deer |  |
| `03021b` | 197147 | steam |  |
| `03021c` | 197148 | worm |  |

### Constable's office (screen 3, `0303`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `030300` | 197376 | branch carvings | Atmosphere only. |
| `030301` | 197377 | doorway | This doorway goes to screen one. "USE DOORWAY" for quick exit. |
| `030302` | 197378 | doorway | This doorway goes to screen two. USE DOORWAY for quick exit. |
| `030303` | 197379 | TS to SCREEN1 | Use with doorway 30301. |
| `030304` | 197380 | TS for SCREEN2 | Use with doorway 30302. |
| `030305` | 197381 | computer port | If port state=0, Constable text "Do not disturb." If state=1 (conv result in @0,0), can get 1~3 Constable report. If state=2 (@5,2,72)&3030E inactive&30314 bird state=1 (fed), get 1~9 (tricorder reading). If state=3&3030E inactive&30314 state=1, get 1~10. |
| `030306` | 197382 | compost pipe | Atmosphere only. |
| `030307` | 197383 | window | Triggers Constable 3030E bitmap 3 (jumping back into screen) and timer=10. May need to fix timer depending on length of bitmap 3 animation. |
| `030308` | 197384 | WALK TO DR.HF |  |
| `03030a` | 197386 | Dr. Hyunh-Foertsch |  |
| `03030b` | 197387 | basket |  |
| `03030c` | 197388 | computer | USE with TRICORDER 7001. TIMER RESULT: Change bitmap=2, command 3030E talk 3030C, text string 1@6,2, reset 3030C timer=0. |
| `03030d` | 197389 | OPEN QUARANTINE |  |
| `03030e` | 197390 | Constable LLiksze | Temporary location 525,380. Bitmap: 0-1 idle, 2 talk, 3 jump off screen, 4 return, 5 agitated. TIMER: 3030E get 3030E and reset timer=0. GET: If 3030E state=3, deactivate 3030E. If 3030E state=4, bitmap=0. If 3030E state=5, change bitmap=5, @7,3. |
| `03030f` | 197391 | MASK1 | TIMER IS FROM 6,2,3... MAKES DR. HF APPEAR ON THE SCREEN Screen result sets advice to null when HF appears on the screen or else it will say wait until dr.hf gets here and you dont want to move on to the next piece of advice. |
| `030310` | 197392 | MASK2 |  |
| `030311` | 197393 | MASK3 |  |
| `030312` | 197394 | FINISH WORLD |  |
| `030313` | 197395 | braiding | Atmosphere only. |
| `030314` | 197396 | Veronda bird | Screen start-up settings: 10 Talk 30314. Triggers conversation 16,0. In result, 10 Talk 3030E (constable LLiksze). Will cry for Constable if 3030E not in screen 4, 30317 is state 0 and 10 tries to use 7001 with port 30305. |
| `030315` | 197397 | window | Generic window on the far left. |
| `030316` | 197398 | WHO BEAMED DOWN? | CHECKS TO SEE WHO IS IN THE AWAY TEAM. |
| `030317` | 197399 | BIRD-Announcement | just the bitmap. Timer is fired off when away team beams down. Forces V. bird to announce the arrival and foreces the head away team member to talk the Constable. |
| `030318` | 197400 | computer | This is the top part of the computer... just a copy of 3030c withthe timers ripped out. |
| `030319` | 197401 | PICARD |  |
| `03031a` | 197402 | RIKER |  |
| `03031b` | 197403 | DATA |  |
| `03031c` | 197404 | TROI |  |
| `03031d` | 197405 | WORF |  |
| `03031e` | 197406 | CRUSHER |  |
| `03031f` | 197407 | GEORDI |  |
| `030320` | 197408 | CARLSTROM |  |
| `030321` | 197409 | BUTLER |  |
| `030322` | 197410 | TZUDAN CHEAT |  |
| `030323` | 197411 | SHUTTLE CHEAT |  |
| `030324` | 197412 | COM PORT LIGHT |  |
| `030325` | 197413 | Constable LLiksze | Temporary location 525,380. Bitmap: 0-1 idle, 2 talk, 3 jump off screen, 4 return, 5 agitated. TIMER: 3030E get 3030E and reset timer=0. GET: If 3030E state=3, deactivate 3030E. If 3030E state=4, bitmap=0. If 3030E state=5, change bitmap=5, @7,3. |
| `030326` | 197414 | invalidat region |  |
| `030327` | 197415 | ACTIVATE DR.HF |  |
| `030328` | 197416 | MASK-COMPUTER |  |

### Laboratory (screen 4, `0304`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `030400` | 197632 | sensor array |  |
| `030401` | 197633 | TS for ENTRY |  |
| `030402` | 197634 | entrance |  |
| `030403` | 197635 | biotable |  |
| `030404` | 197636 | compost pipe |  |
| `030405` | 197637 | computer |  |
| `030406` | 197638 | NEUROSCAN FLAG |  |
| `030407` | 197639 | piping |  |
| `030408` | 197640 | piping |  |
| `030409` | 197641 | piping |  |
| `03040a` | 197642 | piping |  |
| `03040b` | 197643 | sonic scope base | TIMER RESULT set by examining samples: Kill @13,0,2, wake @13,0,7 ZZolis option. \*\*\*\*\*\* NOT USED \*\*\*\*\*\* |
| `03040c` | 197644 | sonic scope | Timer result: Set by examine samples: @13,0,2 wake 13,0,7 ZZolis conversation. IF WORKS, REMOVE USE #4 |
| `03040d` | 197645 | table |  |
| `03040e` | 197646 | keyboard-inactive | Keyboard. |
| `03040f` | 197647 | pumps |  |
| `030410` | 197648 | ZZOLIS CHEAT | Wakes @4,0 conversations otherwise woken by Melas, Constable, Iydia and examining samples with sonic scope. Also allows ZZolis to be accessible (@13,0) when using comm console. |
| `030411` | 197649 | MASK-lowersonictble |  |
| `030412` | 197650 | MASK2-ENTRANCE |  |
| `030413` | 197651 | counter |  |
| `030414` | 197652 | bioprobe |  |
| `030415` | 197653 | comm port | USE 7001 or with 30415: If 30415 state=0, do 30415 LOOK. ZZolis conversation @4,4 changes 30415 state=1. If 30415 state 1, change 30431 biotable port state=1, advice timer 4,21=90, change 30415 state=0. Can then use 7001/7000 with biotable port to load scans. |
| `030416` | 197654 | computer | USE comm port to talk to others. Timer kills hailing Melas option. |
| `030417` | 197655 | carcass | 30406 HAS NOT BEEN DONE IF ST 0 |
| `030418` | 197656 | carcass | USE #2 (with 7001) text @10,7, wake 2,3,0&2,3,16. USE #3 with 30403 at 455,260 within 5. If nothing at 365,230&365,210, drop 30418 at 365,210, change name, state=1, reset its timer=3. TIMER: If 30418 @365,210, text @10,8, reset timer=0, wake @2,3,0&@2,3,16. |
| `030419` | 197657 | carcass | USE #3: Use with biotable 30403 if nothing at 365,230&365,210. Drop 30419 at 365,230, change name and reset its timer=1. TIMER: If 30419 at 365,230, text @10,10 & reset timer=0. LOOK #2: Sets advice 4,13,25. LOOK #3: Resets timer=1. |
| `03041a` | 197658 | bulb |  |
| `03041b` | 197659 | MASK-BIOTABLE |  |
| `03041c` | 197660 | screen |  |
| `03041d` | 197661 | MASK-COMP.SCRN RGHT |  |
| `03041e` | 197662 | TS COMM CONSOLE |  |
| `03041f` | 197663 | SONIC SCOPE-TS 4 WK |  |
| `030420` | 197664 | BIOTABLEPORT LIGHT |  |
| `030421` | 197665 | MASK-UPPER SONIC TB |  |
| `030422` | 197666 | boar |  |
| `030423` | 197667 | COMM LIGHT |  |
| `030424` | 197668 | Consultant Iydia | @1,1,10-3,7 and @0,1,30-3,7 set timer 30416=5. TIMER RESULT: 10 Talk to 30424, Reset Timer=0 |
| `030425` | 197669 | Healer ZZolis | TIMER: 10 Talk to 30425, reset timer=0 |
| `030426` | 197670 | field unit A | USE field unitA in canyon biotope (screen six) only or it will stall. To use, USE microgenerator with port. LOOK at map (this triggers destinations). USE field unit with caverns/crater/pit. USE bioprobe with field unit to get sample in inventory. |
| `030427` | 197671 | field unit B | USE field unitB 30427 in scr 7 swampforest biotope only. Stalls in other screens. USE microgenerator 3041F with port 3071B. LOOK at map 3070B (activates destination tunnels). USE field unit with TUNNEL1/2/3/4. USE bioprobe 30414 with field unit to get samples. |
| `030428` | 197672 | field unit C |  |
| `030429` | 197673 | COMM PORT LIGHT |  |
| `03042a` | 197674 | MASK-K.B AND DESK |  |
| `03042b` | 197675 | MASK-COMPOST #1 |  |
| `03042c` | 197676 | MASK-COMPOST #2 |  |
| `03042d` | 197677 | Tracker Melas | TIMER: 10 Talk 3042D, reset timer=0 |
| `03042e` | 197678 | mole scan |  |
| `03042f` | 197679 | gibbon scan | Look result 3042f state=1, does 3042F look, wakes @1,1,20-3,7/@2,2,10-8. |
| `030430` | 197680 | boar scan |  |
| `030431` | 197681 | biotable port | ZZolis @4,4 change 30415 commport state=1. Use 30415 with 7000/7001: If 30415 state=1, change 30431 state=1. USE with 7000/7001: if state=1 and no object at 365,230,activate 30434 neuroscans, 30431 state=2. If 30431=2&30434@scr4:deactivate 30434, 30431 state=1 |
| `030432` | 197682 | MASK-COMM PORT |  |
| `030433` | 197683 | ADVICE FIRE! ON CAR | Timer flag to check when the player is through examining the carcasses... |
| `030434` | 197684 | neuroscans |  |
| `030435` | 197685 | @1,1,10,20,40 CHECK | THIS FLAG CHECKS TO SEE IF THE USER HAS TALKED WITH MELAS ABOUT THE CARCASSES, ONCE DONE SO, IT KILLS 1,0,80-3/7 AND DROPS BACK TO SITUATION 0. (WHAT A DRAG!) |
| `030436` | 197686 | 1 AND 2 FLAG CHECK | SINCE THIS BEAST IS A PIECE OF SHIT, IT CAN ONLY CHECK CONDITIONS ON 4 FLAGS (GEESH!), SO I HAD TO MOD 2 FLAGS TOGETHER. THIS CHECK CAN BE LOCATED AT 1,0,10-3/7 AND 1,1,60-3/7 |
| `030437` | 197687 | IYDIA AND SAMPLES | This is a check to make sure the player has obtained the samples as well as talked with Iydia before talking to ZZolis. |
| `030438` | 197688 | EXMNE CARCASS DONE | To keep the player in line and keep them from doing things out of order, after the player gets through examining the carcasses a timer is fired off the see that they go through the whole conversation with melas and that they have talked to the Constable 2nd x. |
| `030439` | 197689 | IYDIA-TALKCARCASS | THIS FLAG WILL MONITOR WHEN THE PLAYER TALKS TO IYIDA ABOUT THE CARCASSES. WHEN THIS OBJECT HITS ST 3 IT WILL DROP BACK TO SITUATION 1. REASON: SO THAT THE COMPUTER KNOWS THAT THE PLAYER HAS SELECTED ALL THREE CARCASSES IN ANY ORDER. |
| `03043a` | 197690 | XTRA CARCASS FLAG |  |
| `03043b` | 197691 | GLOWING SENSORY ARY |  |
| `03043c` | 197692 | SONIC CHECK CAR. 1 | This is a flag to check to see if something is already on the sonic scope. If st=1 then something is on it and this will keep the user from putting multiple objects on the sonic scope. If st=0, nothing is there. |
| `03043d` | 197693 | SONIC CHECK CAR. 2 |  |
| `03043e` | 197694 | SONIC CHECK CAR. 3 |  |
| `03043f` | 197695 | ts -Sensory Array |  |
| `030440` | 197696 | 1X.TRI COMM PORT |  |
| `030441` | 197697 | TS COMM PORT |  |

### Shuttle dock (screen 5, `0305`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `030500` | 197888 | TS for path |  |
| `030501` | 197889 | path |  |
| `030502` | 197890 | shuttle | USE #2: If 30502 state=1 (triggered by @6,5,30-8) & Away Team within 175 pixels, set 30502 timer=5 and change its bitmap=1. TIMER RESULT: Screen 16,0, deactivate 30504 harmonic collector & 3030A Dr. H-F, activate 3090A harmonic collector & 30900 Dr. H-F. |
| `030503` | 197891 | shuttle dock bitmap |  |
| `030504` | 197892 | mountains | Setting only. |
| `030505` | 197893 | filiptus tree |  |
| `030506` | 197894 | TS for bay exit |  |
| `030507` | 197895 | shuttle dock entry |  |
| `030508` | 197896 | SHUTTLE CHEAT |  |
| `030509` | 197897 | sensor array |  |
| `03050a` | 197898 | charging unit | If microgenerator is in state 5 (03050c), then it is discharged. User should be able to use the microgenerator on the charger at any time. |
| `03050b` | 197899 | M.G. in place |  |
| `03050c` | 197900 | microgenerator |  |
| `03050d` | 197901 | shuttle dock |  |
| `03050e` | 197902 | door |  |
| `03050f` | 197903 | VALIDATE REGION 19 | SINCE THE BEAST IS A PIECE OF CRAP, I CANNOT VALIDATE A POLYGON UNLESS I AM ON THAT SCREEN IN QUESTION!! ARGH!!!! SCREEB 5, PATH POLY #19 |
| `030510` | 197904 | SHUTTLE TIMER |  |
| `030511` | 197905 | microgenerator | This is NOT the real microgenerator. It's only use is for the hot spot. |
| `030512` | 197906 | SHUTTLE CHECK | If in state 1, then enable user control when player enters screen 5. Purpose: Just in case the user uses the path then switch to another character and uses the shuttle. (If shuttle is in state 1.) Its set when user uses path and the shuttle is in state 1. |
| `030513` | 197907 | A.S. - walk to shut | Forces all chars to walk to towards shuttle. The shuttle will take off. |
| `030514` | 197908 | ALL MALES GOING DWN | Purpose: Just in case the user takes all males down to the power grid. Since they cannot use the utilities trunk, the have to beam back to the ship and beam back down. When they reach shuttle bay, it will check to see if this is 1. if so, reset timer on shutle |

### Canyon biotope (screen 6, `0306`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `030600` | 198144 | TS for PATH |  |
| `030601` | 198145 | path |  |
| `030602` | 198146 | FIRE ADIVCE! | This timer will be checking to see if all the samples are in your inventory... if so, adivce will be updated... |
| `030603` | 198147 | CAVERN CHECK 1 |  |
| `030604` | 198148 | sensor |  |
| `030605` | 198149 | caverns | USE with 30426 field unitA. Drop at 310,390, 30427 use 30605. Then activate 30611, change 30605 state=1. USE with 30427 field unitB. Drop at 310,390, activate 30606, 30427 use 30606. USE with 30428 field unitC. Drop at 310,390, activate 3061B, 30428 use 3061B. |
| `030606` | 198150 | CAVERN STALL | 30427 field unitB and 30428 field unitC are not configured for canyon biotope, therefore this is the stall point. Stops 30427/8, triggers @10,16 and deactivates 30606. |
| `030607` | 198151 | Caverns A.S |  |
| `030608` | 198152 | flock |  |
| `030609` | 198153 | volcano |  |
| `03060a` | 198154 | screen |  |
| `03060b` | 198155 | canyon map |  |
| `03060c` | 198156 | branches |  |
| `03060d` | 198157 | power port | Use with microgenerator 3050c.Drop 3050C state=1. Deactivate 3060A screen. Activate 3060B canyon map. Activate 30608 flock. |
| `03060e` | 198158 | antenna |  |
| `03060f` | 198159 | skull |  |
| `030610` | 198160 | CRATER CHECK 2 |  |
| `030611` | 198161 | FIELD UNIT RETURN | USE #1: 30426 can use. USE #2: 30427 can use. USE #3: 30428 can use. |
| `030612` | 198162 | genser sample | USE with BIOPROBE 30414: do LOOK. USE with SONIC SCOPE 30403, 10 at 265,330. If no object at 215,245 (ensures no carcass at sonic scope drop), then trigger @10,14 and change 30618 state=1. USE #3: If 30617,30618,3070F,30719 states=1, wake @4,4, 3040B timer 40. |
| `030613` | 198163 | CRATER A.S. |  |
| `030614` | 198164 | PIT A.S. |  |
| `030615` | 198165 | PIT CHECK 3 | THIS IS TO HELP OUT ON ADVICE. IF ALL SET TO 1, THEN SET ADVICE AND FIRE IT! |
| `030616` | 198166 | caverns | This is the dummy caverns. |
| `030617` | 198167 | umblumba sample | USE with BIOPROBE 30414: do LOOK. USE with SONIC SCOPE 30403, 10 at 265,330. If no object at 215,245 (ensures no carcass at sonic scope drop), then trigger @10,14 and change 30618 state=1. USE #3: If 30617,30618,3070F,30719 states=1, wake @4,4, 3040B timer 40. |
| `030618` | 198168 | sunil sample | USE with BIOPROBE 30414: do LOOK. USE with SONIC SCOPE 30403, 10 at 265,330. If no object at 215,245 (ensures no carcass at sonic scope drop), then trigger @10,14 and change 30618 state=1. USE #3: If 30617,30618,3070F,30719 states=1, wake @4,4, 3040C timer 1. |
| `030619` | 198169 | pit | This is the dummy pit. |
| `03061a` | 198170 | crater | USE with 30426 field unitA. Drop 310,390, 30426 use 3061A, then trigger 30611, change 3061A state=1. USE with 30427 field unitB & 30428 field unitC. 30427/8 not configured for canyon biotope, triggers 3061B crater/pit stall, 30427/30428 use 3061B. |
| `03061b` | 198171 | PIT/CRATER STALL | 30427 field unitB and 30428 field unitC are not configured for canyon biotope, so this is the stall point. Stops 30427/8, triggers @10,16 and deactivates 3061B. |
| `03061c` | 198172 | crater | This is the dummy crater. |
| `03061d` | 198173 | check m.g. status |  |
| `03061e` | 198174 | MG DIED TIMER |  |
| `03061f` | 198175 | FIELD UNIT DONE | THIS WILL CHECK TO SEE IF THE PLAYER HAS SENT THE FIELD UNIT OUT TO ALL THE PLACES IN THE BIOTOPE, ONCE DONE SO, IT WILL SET THIS OBJ TO 1. CHECKED IN THE A.S. OBJECTS. |
| `030620` | 198176 | pit | USE with 30426 field unitA, drop 310,390, use 30620 then triggers 30611, change 30620 state=1. USE with 30427/8 field unitB/C. Not configured for this biotope, so activate 3061B crater/pit stall, 30427/8 use 3061B. |
| `030621` | 198177 | ALL SAMP IN F.U. ? |  |
| `030622` | 198178 | SUNIL CHECK | 030618 set SUNIL CHECK TO 1. In use #4 |

### Bogforest biotope (screen 7, `0307`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `030700` | 198400 | TS for PATH |  |
| `030701` | 198401 | path |  |
| `030702` | 198402 | grotkee tree | GET 30702 gets 30702 RESULT: Reset 30703 jurjur timer 6 seconds. TIMER RESULT: 30703 jurjur timer=30. This is setting the deactivation for the animation. GET #2: ADVICE 7,7,25 |
| `030703` | 198403 | jur jur |  |
| `030704` | 198404 | bird | bitmap of a bird flying. |
| `030705` | 198405 | mountains | Atmosphere only. |
| `030706` | 198406 | mountains | Atmosphere only. |
| `030707` | 198407 | derwin tree | Atmosphere only. |
| `030708` | 198408 | screen |  |
| `030709` | 198409 | antenna | Use with tricorder triggers look. |
| `03070a` | 198410 | antenna | Use with 7001 tricorder triggers look. |
| `03070b` | 198411 | Bogforest map | Change 3070B state=1, do look, activate 30714,30715,30716,30717. Reset advice 7,12,0. |
| `03070c` | 198412 | skull |  |
| `03070d` | 198413 | skull |  |
| `03070e` | 198414 | neerowolf sample | USE with BIOPROBE 30414: do LOOK. USE with SONIC SCOPE 3040C, 10 at 265,330. If no object at 215,245 (ensures no carcass at sonic scope drop), then triggers @10,2 ("creature mistagged") and change 3070E state=1. If 30602,30612,3070E states=1, wake @4,2,0-2/7. |
| `03070f` | 198415 | granger sample | USE with BIOPROBE 30414: do LOOK. USE with SONIC SCOPE 30403, 10 at 265,330. If no object at 215,245, then trigger @10,20 and change 3070F state=1. USE #3: If 30617,30618,3070F,30719 states=1, then wake @4,4 and set 3040B timer 40 (opens hail ZZolis option). |
| `030710` | 198416 | NOT USED. | USE with BIOPROBE 30414: do LOOK. USE with SONIC SCOPE 30403, 10 at 265,330. If no object at 215,245 (ensures no carcass at sonic scope drop), then triggers @10,20 ("neural pathways drained of electrical energy") and changes 30710 state=1. |
| `030711` | 198417 | comte sample | USE with BIOPROBE 30414: do LOOK. USE with SONIC SCOPE 30403, 10 at 265,330. If no object at 215,245 (ensures no carcass at sonic scope drop), then triggers @10,21 ("neural pathways nearly drained of electrical energy), change 30711 state=1. |
| `030712` | 198418 | sensor | Atmosphere only. |
| `030713` | 198419 | TUNNEL CHECK 1 |  |
| `030714` | 198420 | tunnel 1 | USE with 30427 field unitB, drop 430,385, use 30714 then trigger 3071A field unit return, change 30714 state=1. USE with 30426/8 field unitB/C which aren't configured for this biotope, so trigger drop 430,385, activate 30718 field unit stall, 30426/8 use 30718 |
| `030715` | 198421 | tunnel 2 |  |
| `030716` | 198422 | tunnel 3 |  |
| `030717` | 198423 | tunnel 4 |  |
| `030718` | 198424 | FIELD UNIT STALL | Since 30426 field unitA and 30428 field unitC are not configured for swampforest biotope, USE with TUNNEL activates this stall point. USE result: Stop 30426/8, trigger @10,16 ("field unit stalled") and deactivate 30718. |
| `030719` | 198425 | dyerwood sample | USE #4 -> sets advice for the next thing to do and also sets the sonic scope 03040c timer to 1 second... This waks up the ZZolis option. USE #5 IF NOT TALKED TO IYDIA BUT EXAMINED SAMPLES, IT WILL SET OFF 30437 TIMER, AFTR TALK TO IYDIA, WAKE ZZOLIS. |
| `03071a` | 198426 | FIELD UNIT RETURN |  |
| `03071b` | 198427 | power port | USE with 3071F, drop 3071F at 250,375, activate 30708,3070B,30712, use#3 Hey Kyle, I think they need to turn on the kiosk. |
| `03071c` | 198428 | tunnel 1 | This is the dummy tunnel 1 |
| `03071d` | 198429 | tunnel 2 | This is the dummy tunnel 2 |
| `03071e` | 198430 | TUNNEL1 A.S. | Change state of 30714 tunne to state 1, so it will get the samples. |
| `03071f` | 198431 | TUNNEL2 A.S. | Changes the state of 30715 to state 1, so the field unit can get the samples. |
| `030720` | 198432 | TUNNEL3 A.S. | Changes the state 30716 tunnel 3 to state 1... so the field unit can get the field sample. |
| `030721` | 198433 | TUNNEL4 A.S. | Changes the 30717 to state 1 so the field unit can get the sample. |
| `030722` | 198434 | tunnel 3 | This is the dummy tunnel 3 |
| `030723` | 198435 | tunnel 4 |  |
| `030724` | 198436 | CHECK M.G. STATUS |  |
| `030725` | 198437 | FIRE ADIVCE! | This timer will be checking to see if all the samples are in your inventory... if so, adivce will be updated... |
| `030726` | 198438 | MG DIED TIMER |  |
| `030727` | 198439 | ANIMAL CTRL TIMER. |  |
| `030728` | 198440 | FIELD UNIT DONE | THIS WILL CHECK TO SEE IF THE PLAYER HAS SENT THE FIELD UNIT OUT TO ALL THE PLACES IN THE BIOTOPE, ONCE DONE SO, IT WILL SET THIS OBJ TO 1. CHECKED IN THE A.S. OBJECTS. |
| `030729` | 198441 | ALL SAMP IN F.U. ? | Checks to see if all the field unit states are set to 1, that meanes that they HAVE the samples, but they are in the field units and that they need to have the bioprobe in order to extract it. |
| `03072a` | 198442 | TUNNEL CHECK 2 |  |
| `03072b` | 198443 | TUNNEL CHECK 3 |  |
| `03072c` | 198444 | TUNNEL CHECK 4 |  |
| `03072d` | 198445 | DYERWOOD CHECK | 030719 set DYERWOOD CHECK TO 1. In use #4 |

### Marine biotope (screen 8, `0308`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `030800` | 198656 | TS for PATH |  |
| `030801` | 198657 | path |  |
| `030802` | 198658 | jellycorals |  |
| `030803` | 198659 | FIRE ADIVCE! | This timer will be checking to see if all the samples are in your inventory... if so, adivce will be updated... ONCE SAMPLES ARE IN INVENTORY, SET 30F08 TO 1 SO ADIVCE WON'T FIRE OFF AGAIN. JUST IN CASE YOU GO THROUGH IN A NONLINEAR ORDER. |
| `030804` | 198660 | jellycorals |  |
| `030805` | 198661 | jellycorals |  |
| `030806` | 198662 | edlen sample | USE #4 -> sets advice for the next thing to do and also sets the sonic scope 03040c timer to 1 second... This waks up the ZZolis option. |
| `030807` | 198663 | kordic sample | just an extra sample that you get from the jelly corals |
| `030808` | 198664 | grath sample |  |
| `030809` | 198665 | birkby sample |  |
| `03080a` | 198666 | MG DIED TIMER |  |
| `03080b` | 198667 | antenna |  |
| `03080c` | 198668 | antenna |  |
| `03080d` | 198669 | habitat pools |  |
| `03080e` | 198670 | CHECK M.G. STATUS | TS FOR PATH CHECKS THAT STATUS... IF STATE 1, THEN MG IS ON THE SCREEN SO DISCHARGE IT. WHEN YOU GET THE MICROGENERATOR, IT SETS IT BACK TO 0. |
| `03080f` | 198671 | skull |  |
| `030810` | 198672 | skull |  |
| `030811` | 198673 | power port | USE with 3050c, deactivate 30813, activate 30812, 30802,30803,30804,30805, ADVICE 8,7,0. Use result #3: If 3041F @ 355,365, scr 8,8,0. USE #4: If 3041F@355,365, scr 8,9,0. USE #5: If 3041F @ 355,365, scr 8,11,0. |
| `030812` | 198674 | marine map | LOOK result: 30804,30819,30802,30803,30805 TO STATE 0, change 30812 state=1. |
| `030813` | 198675 | screen |  |
| `030814` | 198676 | sensor |  |
| `030815` | 198677 | habitat pools |  |
| `030816` | 198678 | habitat272 |  |
| `030817` | 198679 | habitat272 |  |
| `030818` | 198680 | habitat272 |  |
| `030819` | 198681 | jellycorals |  |
| `03081a` | 198682 | habitat273 |  |
| `03081b` | 198683 | habitat273 |  |
| `03081c` | 198684 | MASK |  |
| `03081d` | 198685 | JELLY - 30804 A.S. |  |
| `03081e` | 198686 | JELLY-30819 A.S |  |
| `03081f` | 198687 | HABITATPOOLS 1 A.S. | USE RESULTS 1,2 ARE ADVICE. USE RESULTS 3 - SET STATE 30815(HABITAT POOLS) TO STATE 1, COMMAND TO WALK BACK TO ORIG POS. |
| `030820` | 198688 | FIELD UNIT RETURN |  |
| `030821` | 198689 | HABITATPOOLS2 A.S. |  |
| `030822` | 198690 | JELLY1 - 30802 A.S. |  |
| `030823` | 198691 | JELLY CHECK 1 |  |
| `030824` | 198692 | JELLY3 - 30805 A.S. |  |
| `030825` | 198693 | FIELD UNIT DONE | THIS WILL CHECK TO SEE IF THE PLAYER HAS SENT THE FIELD UNIT OUT TO ALL THE PLACES IN THE BIOTOPE, ONCE DONE SO, IT WILL SET THIS OBJ TO 1. CHECKED IN THE A.S. OBJECTS. |
| `030826` | 198694 | ALL SAMP IN F.U. ? | Checks to see if all the field unit states are set to 1, that meanes that they HAVE the samples, but they are in the field units and that they need to have the bioprobe in order to extract it. |
| `030827` | 198695 | jellycorals |  |
| `030828` | 198696 | jellycorals |  |
| `030829` | 198697 | jellycorals |  |
| `03082a` | 198698 | jellycorals |  |
| `03082b` | 198699 | jelly corals 1 |  |
| `03082c` | 198700 | jelly corals 2 |  |
| `03082d` | 198701 | jell corals 3 |  |
| `03082e` | 198702 | jelly corals 4 |  |
| `03082f` | 198703 | CHECK-RIGHT JELLY |  |
| `030830` | 198704 | CHECK - LEFT JELLY |  |
| `030831` | 198705 | LEFT FIELD STALL | 30427 field unitB and 30428 field unitC are not configured for canyon biotope, therefore this is the stall point. Stops 30427/8, triggers @10,16 and deactivates 30606. |
| `030832` | 198706 | RIGHT FIELD STALL | 30427 field unitB and 30428 field unitC are not configured for canyon biotope, therefore this is the stall point. Stops 30427/8, triggers @10,16 and deactivates 30606. |
| `030833` | 198707 | JELLY CHECK 2 |  |
| `030834` | 198708 | JELLY CHECK 3 |  |
| `030835` | 198709 | JELLY CHECK 4 |  |
| `030836` | 198710 | EDLEN CHECK | 030806 set EDLEN CHECK TO 1. In use #3 |

### Quarantine shelter (screen 9, `0309`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `030900` | 198912 | Dr. Hyunh-Foertsch |  |
| `030901` | 198913 | TS for PATH |  |
| `030902` | 198914 | SULTIS-ENTRANCE CHK | CHECKS TO SEE IF SULTS IS AT THE DOOR AND THE GATES ARE OPEN.. IF 3090B (SULTIS) IN ST 2 AND 30923 (CONSOLE 1) IN ST 1 (OPEN) THEN THE SULTIS WILL ENTER THE COMPOUND. |
| `030903` | 198915 | Watcher Tzudan |  |
| `030904` | 198916 | field generator | @10,17 |
| `030905` | 198917 | field generator | @10,17 |
| `030906` | 198918 | quarantine shelter | Missing mask Conversation changes state=1. Conversation changes state=0. |
| `030907` | 198919 | path |  |
| `030908` | 198920 | SULTIS 10SEC CHK |  |
| `030909` | 198921 | quarantine shelter | Missing mask. Ask Eric Grotke, ex. 342 |
| `03090a` | 198922 | harmonic collector | 0=single frame of trap, closed 1=trap open, antenna 2=sultis reptile approaching 3=sultis reptile absorbing 4=creature zapped 5=creature zapped 6=trap zapping nothing 7=sultis escaping 8=empty trap closing. TIMER=3090A if state 2, change state=3. |
| `03090b` | 198923 | sultis reptile |  |
| `03090c` | 198924 | MASK-GATE18INCF.G. |  |
| `03090d` | 198925 | cage | USE Tricorder 7001 with cage. Wakes @5,1 questions about strange ionic readings. |
| `03090e` | 198926 | worm |  |
| `03090f` | 198927 | MASK-BEHIND STAIR |  |
| `030910` | 198928 | SULTIS CHEAT |  |
| `030911` | 198929 | gate | USE CONSOLE1 30924. This activates console's "ON" light and "opens" gate 30911 by triggering 30911 timer. TIMER (set by console1 30924): Set 30912 timer=2. GET: If 30924 state=0, then change 30912 bitmap&state=2. |
| `030912` | 198930 | gate | TIMER: Activate 30914 and set timer 4, 30912 get 30912. GET: If 30924 (console2) state=1 (it's "ON"), then change 30912 bitmap&state=1 ("close gate"), activate 30913 and set its timer=4. |
| `030913` | 198931 | gate | Timers can only have one result. Work-around: Have 30913 get itself. TIMER RESULT(30912 activates): 30913 get 30913, reset 30914 timer 6. If 30924 console2 state=0, change 30914 bitmap&state=2. If 30924 state=1, change 30914 bitmap&state=1. |
| `030914` | 198932 | gate | Since timers only have one result, work-around is using GET. TIMER result: 30914 get 30914, reset 30915 timer 8. GET: If 30924 state=0, change 30914 bitmap&state=2. If 30924 state=1, change 30914 bitmap&state=1. |
| `030915` | 198933 | gate | TIMER: 30915 get 30915, reset 30916 timer=10. GET: If 30924 state=0, change 30915 bitmap&state=2. If 30924 state=0, change 30915 bitmap&state=1. |
| `030916` | 198934 | gate | Timer: 30916 get 30916, reset 30917 timer 12. GET: If 30924 state=0, set 30916 bitmap&state=2. If 30924 state=1, set 30916 bitmap&state=1. |
| `030917` | 198935 | gate | TIMER: 30917 get 30917, set 30918 timer 14. GET: If 30924 console2 state=0, change 30917 bitmap&state=2. If 30924 state=1, change 30917 bitmap&state=1. |
| `030918` | 198936 | gate | TIMER: 30918 get 30918 (last gate to open/close). GET: If 30924 console1 state=0, change 30918 bitmap&state=1. If 30924 state=1, change 30918 bitmap&state=2. |
| `030919` | 198937 | MASK-GATE17 |  |
| `03091a` | 198938 | MASK-GATE16 |  |
| `03091b` | 198939 | MASK-GATE15 |  |
| `03091c` | 198940 | INVALIDATE POLY#27 | Using the shuttle causes this... It's in the timer result... Invalidates pathpoly #30, so that the away teamm cannot enter where the harmonic collector resides. Failure condition. |
| `03091d` | 198941 | SULTIS REVERSE BIT |  |
| `03091e` | 198942 | MASK-GATE14 |  |
| `03091f` | 198943 | MASK-GATE13 |  |
| `030920` | 198944 | SULTIS REVERSE CHK | IF SULTIS IS AT DOOR (3090B ST 2) AND GATES ARE CLOSED (30923 ST 1) THEN SULTIS WILL LEAVE. |
| `030921` | 198945 | MASK-GATE12 |  |
| `030922` | 198946 | MASK-GATE11 |  |
| `030923` | 198947 | console 1 | If 30923 state=0, change 30923 bitmap&state=1. If 30923=1, then 30911 reset timer=2 and bitmap&state=1, 30911 get 30911,Stop here. If 30923 state=1, change to 30923 bitmap&state=0. If 30923 state=0, change 30911 bitmap&state=0, advice 9,27 timer=0, Stop here. |
| `030924` | 198948 | console 2 | SETS THE TRAP AND TIMERS ON 30902,30920,3090B AND SETS CONSOLE 2 TO STATE 0. |
| `030925` | 198949 | console 3 | TIMER RESULT: 3090A use result #10 resets 30925 timer=5 if 30918 state=1, 30924 state=1, 3090A state=4, 30925 state=1: Then 3090A state=8, 30900 Dr. Hyunh-Foertsch 1text string, 30900 1@9,0, 30925 timer=0. #3 screen kills advice. |
| `030926` | 198950 | MASK-GATE10 |  |
| `030927` | 198951 | MASK-FRONTRIGHTWALL |  |
| `030928` | 198952 | MASK-RIGHTF.G. HEAD |  |
| `030929` | 198953 | WALK TO CONSOLE3 |  |
| `03092a` | 198954 | WALK TO CONSOLE2 |  |
| `03092b` | 198955 | MASK-LEFT_F.G._HEAD |  |
| `03092c` | 198956 | MASK-CONSOLE3 |  |
| `03092d` | 198957 | MASK-CONSOLE2 |  |
| `03092e` | 198958 | MASK-CONSOLE1 |  |
| `03092f` | 198959 | WALK TO CONSOLE1 |  |
| `030930` | 198960 | ts for TZUDAN |  |
| `030931` | 198961 | ts-TZUDAN CONV. |  |
| `030932` | 198962 | ts-TZUDAN CONV. |  |
| `030933` | 198963 | ts-TALK TO HF |  |
| `030934` | 198964 | ts-TALK TO HF 2 |  |
| `030935` | 198965 | ts-TALK TO HF 3 |  |
| `030936` | 198966 | ts-TALK TO HF 4 |  |

### BANTER FLAGS (screen 10, `030a`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `030a00` | 199168 | BF 10 | FLAG SET AT 1,0,40-43/7 smuggling stuff.. |
| `030a01` | 199169 | BF 11 | FLAG SET AT 1,0,60-3/7 Talking about the power outages. |
| `030a02` | 199170 | BF 12 | SET TO 1 AT 1,1,0-3/7 CHECKED AT 1,1,60-3/7 ENERGY DRAIN |
| `030a03` | 199171 | BF 01 | FIRED OFF AT 1,0,50 CHECKED AT 10-3/7 THANK YOU? THE AWAYTEAM GETS THE FEELING THE THE CONSTABLE DOES NOT LIKE DR.HF |
| `030a04` | 199172 | BF 02 | FIRED OFF AT 0,0,70-3/7 CHECKED AT 0,0,10-3/7... THE AWAY TEAMS FINDS THAT THE CONSTABLE DOES NOT LIKE THEIR BEING THERE. |
| `030a05` | 199173 | BF 21 | Returning back to the Constable for the 2nd time...Set at 0,1,10-3/7.. Fired off at 0,1,40/50-7 |
| `030a06` | 199174 | BF 22 | Talking to the Constable for the 2nd time... set at 0,1,30-3/7 Fired off at 0,1,40/50-7 |
| `030a07` | 199175 | BF 30 | This is the Iydia Banter flag... set off at 2,3,40-3/7 fired off at 2,3,50-8 |
| `030a08` | 199176 | BF 31 | Talking to Iydia... set at 2,3,20-3/7 and fired off at 2,3,50.. |
| `030a09` | 199177 | BF 40 | TALKING TO ZZOLIS... SET OFF AT 4,3,10-2/7 FIRED OFF AT 4,3,20-3/7 |
| `030a0a` | 199178 | BF 41 | TALKING TO ZZOLIS... SET TO 1 AT 4,5,0-3/7 |
| `030a0b` | 199179 | BF 50 | TZUDAN CONVERSATION... SET UP AT 5,2,20-3/7 FIRED OFF AT 5,2,70-3/7 |
| `030a0c` | 199180 | BF 51 | TZUDAN CONVERSATION... SET UP AT 5,2,10-3/7 FIRED OFF AT 5,2,70-3/7 |
| `030a0d` | 199181 | Xtra Banter Chk | fired off at 0,0,50-3/7 |

### FLAGLANDFROMCONVER. (screen 15, `030f`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `030f00` | 200448 | MELAS LINE 1 | 3 dialogue lines within the Melas conversation will trigger this. |
| `030f01` | 200449 | MELAS LINE 2 |  |
| `030f02` | 200450 | MELAS LINE 3 | IF ALL MELAS LINES ARE ST 1, THEN TRIGGER NEXT ADVICE AT 4. |
| `030f03` | 200451 | ADVICE TRIGGER 3 | DONE WITH MELAS. RE: CARCASSES, SMUGGLINE AND POWER OUTAGES. (CHECK 3 FLAGS AT "GOODBYE" ACTION; BOTH SET DURING CONVERSATION.) |
| `030f04` | 200452 | ADVICE TRIGGER 4 | FINISHED 2ND TALK WITH LLIKSZE SET STATES AFTER DIALOGUE LINES OF POWER OUTAGES, AND PERMISSION. (CHECK 2 FLAGS AT "GOODBYE" ACTION' BOTH SET DURING CONVERSATION.) \*\*\*\*\*MAYBE ONLY 1 STATE WILL BE SET(OUTAGES), CAUSE PLAYER WILL ALREADY HAVE PERMISSION??? |
| `030f05` | 200453 | 2ND LLIKSZE 1 |  |
| `030f06` | 200454 | 2ND LLIKSZE 2 |  |
| `030f07` | 200455 | ADVICE TRIGGER 5 | DONE WITH IYDIA CONVERSTAION STATES WILL BE SET AFTER TALKING ABOUT THE CARCASS, FRENGI, AND WATCHERS (CHECK 3 FLAGS AT "GOODBYE" ACTION; ALL ARE SET DURING CONVERSATION.) |
| `030f08` | 200456 | ADVICE TRIGGER 6 | FIELD UNITS AND BIOPROB IN INVENTORY. (CHECK DURING GET RESULT) |
| `030f09` | 200457 | ADVICE TRIGGER 7 | NOTICE DEAD KIOSK. (LOOK RESULT) WILL BE TRIGGERED WHEN USER ENTERS SCREENS 6,7,8. IT WILL ALSO CHECK TO MAKE SURE THAT YOU DON'T HAVE THE MICROGENERATOR IN YOUR INVENTORY. |
| `030f0a` | 200458 | ADVICE TRIGGER 8 | MICROGENERATOR IN INVENTORY??? TRIGGER DURING A GET RESULT. |
| `030f0b` | 200459 | ADVICE TRIGGER 9 | FIRE UP THE KIOSK. (CHECK IF MAP IS ACTIVE; TRIGGER DURING USE RESULT.) |
| `030f0c` | 200460 | ADVICE TRIGGER 10 | SAMPLES COLLECTED. (5 (SAMPLES) FLAGS; SET AND CHECKED DURING USE RESULT WITH BIOPROBE.) |
| `030f0d` | 200461 | ADVICE TRIGGER 11 | ALL SAMPLES EXAMINED. (5 (SAMPLES??) FLAGS; SET AND CHECKED DURING USE RESULT WITH SONICE SCOPE.) |
| `030f0e` | 200462 | ADVICE TRIGGER 12 | FINISHED WITH ZZOLIS (3 FLAGS (CHECK TO SEE WHICH DIALOGUE LINES NEED TO BE FLAGGED); SET IN CONVERSATION, CHECKED AT "GOODBYE" ACTION. \*\*\*\*TAKEN OUT OF THE ADVISOR, PLAYER DOES NOT HAVE TO USE THE TRICORDER ON THE CAGE...\*\*\*\* CONV WILL AUTO COME UP. |
| `030f0f` | 200463 | ADVICE TRIGGER 13 | CAGED TRICORDERED. (1 FLAG; CHECKED AND SET DURING USE RESULT.) |
| `030f10` | 200464 | ADVICE TRIGGER 14 | FINISHED WITH TZUDAN (3 FLAGS (CHECK WHICH DIALOGUE LINES WILL SET OFF FLAGS); SET DURING CONVERSATION, CHECKED AT "GOODBYE" ACTION. |
| `030f11` | 200465 | ADVICE TRIGGER 15 | \*\*\*NOTE\*\*\* MAKE SURE PLAYER CANNOT LEAVE SCREEN 3. FINISHED WITH LLIKSZE(THEORIES) (1 FLAG (NOTE WHICH DIALOGUE LINE WILL SET IT OFF); SET AND CHECK IN CONVERSATION. |
| `030f12` | 200466 | ADVICE TRIGGER 16 | DR. HF FOUND (TRIGGERED DURING CONSTABLE AND COMPUTER TALK.) |
| `030f13` | 200467 | ADVICE TRIGGER 17 | HF EXPLAINS THE SULTIS (FLAG; SET AND CHECKED DURING CONVERSATION) |
| `030f14` | 200468 | ADVICE TRIGGER 18 | ARRIVE AT POWER GRID (FLAG; SET AND CHECKED ON SCREEN STARTUP.) |
| `030f15` | 200469 | ADVICE TRIGGER 19 | LLIKSZE CALLS (TRIGGERED DURING CONVERSATION. FIND OUT WHICH DIALOGUE WILL SET) |
| `030f16` | 200470 | ADVICE TRIGGER 20 | REPHASE ENERGY (TRIGGERED DURING USE (TRICORDER ON UTILITY TRUNK??) RESULT.) |
| `030f17` | 200471 | ADVISOR | CHECKS ALL ADVICE TRIGGERS. IF ST 0, THEN TRIGGER THE ADVICE AND CANCEL THE ONE BEFORE IT. #13 USE DELETED - 30F0E NOT NEEDED... |
| `030f18` | 200472 | ADVICE TRIGGER 0 | 30405 calls this... COMPUTER |
| `030f19` | 200473 | ADVICE TRIGGER 1 | ADVICE 1 TRIGGER.... 30417 ST 1 30418 ST 2 30419 ST 1 FINISH 3 BIOS AND 1 SONIC. 30417,30418,30419 CHECKS THE STATES. |
| `030f1a` | 200474 | ADVICE TRIGGER 2 |  |
| `030f1b` | 200475 | IYDIA LINE 1 |  |
| `030f1c` | 200476 | IYDIA LINE 2 | @2,3,30-3/7 sets to 1. |
| `030f1d` | 200477 | IDYIA LINE 3 |  |
| `030f1e` | 200478 | ZZOLIS LINE 1 |  |
| `030f1f` | 200479 | ZZOLIS LINE 2 |  |
| `030f20` | 200480 | TZUDAN LINE 1 |  |
| `030f21` | 200481 | TZUDAN LINE 2 |  |
| `030f22` | 200482 | 3RD LLIKSZE LINE 1 |  |
| `030f23` | 200483 | 1030-3/7 flag Iydia |  |
| `030f24` | 200484 | TZUDAN FLAG1 | SET AT 5,2,0-3/7 |
| `030f25` | 200485 | TZUDAN FLAG | SET AT 5,3,0-3/7 |
| `030f26` | 200486 | TZUDAN FLAG | SET AT 5,2,30-3/7 |
| `030f27` | 200487 | ADVICE TRIGGER 00 | BEAM DOWN 1ST ADVICE IS TRIGGERED... UNTIL AWAY TEAM GETS THROUGH TALKING TO THE CONSTABLE. |
| `030f28` | 200488 | MELAS LINE 4 |  |
| `030f29` | 200489 | MELAS LINE 5 |  |
| `030f2a` | 200490 | WANT2TALKTOIYDIA? | The player cannot talk to Iydia unless they have talked with Melas and talked about the carcasses and has talked with the Constable about the power outages. |

### Power Grid (screen 16, `0310`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `031000` | 200704 | Exit |  |
| `031001` | 200705 | TS for Entryway |  |
| `031002` | 200706 | Morassia grid |  |
| `031003` | 200707 | screen |  |
| `031004` | 200708 | utilities trunk | USE WITH 31004 trigger @10,18, change 31004 Data/Geordi/Worf/Butler: USE 31004 change 31000=1, 31004=2. |
| `031005` | 200709 | W3S10MASK: pipe |  |
| `031006` | 200710 | utilities network |  |
| `031007` | 200711 | utility monitor |  |
| `031008` | 200712 | lab overview | Atmosphere only. |
| `031009` | 200713 | shuttle overview | Atmosphere only. |
| `03100a` | 200714 | Grid overview | Atmosphere only. |
| `03100b` | 200715 | Constable overview | Atmosphere only. |
| `03100c` | 200716 | canyon overview | Atmosphere only. |
| `03100d` | 200717 | marine overview | Atmosphere only. |
| `03100e` | 200718 | swamp overview | Atmosphere only. |
| `03100f` | 200719 | shelter overview | Atmosphere only. |
| `031010` | 200720 | Constable LLiksze | USE TRICORDER 7001 WITH UTILITIES TRUNK changes trunk state=1. She appears again when Picard, Riker, Troi, Beverly or Carlstrom uses the tricorder with the utilities trunk berating them @8,0. When Data, Geordi, Worf or Butler uses, she appears talking 1@8,1 |
| `031011` | 200721 | SCREEN MASK |  |

<a id="world-4"></a>

## World 4 (`04`): Mertens Orbital Station (Cymkoe IV)

### Transporter room (screen 1, `0401`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `040100` | 262400 | transporter |  |
| `040101` | 262401 | piece of cable | This is the sliced cable after it's beamed off the doctor. |
| `040102` | 262402 | dead woman |  |
| `040103` | 262403 | -mask for wall- | This masks out the wall section so characters can walk behind it. |
| `040104` | 262404 | transporter panel | Control panel in the transporter room. If used, it brings up screen 10 (the transporter panel) where the player can beam the cable off of the doctor. |
| `040105` | 262405 |  |  |
| `040106` | 262406 | TS for TR panel |  |
| `040107` | 262407 | TS for exit |  |
| `040108` | 262408 | door | This doorway leads to the amphitheater (screen 2). |
| `040109` | 262409 | Power Chair | Using this object starts a conversation which can teleport you around the station. |
| `04010a` | 262410 | -startup- | This checks to see who has beamed down. It then sets the states of the seven "Census" objects to either 0 (not present) or 1 (present), and sets up the opening tricorder report. If triggers 41,45 or 46 are untouched (st=2), it wakes them and sets them to st=1. |
| `04010b` | 262411 | Census (Picard) |  |
| `04010c` | 262412 | Census (Riker) |  |
| `04010d` | 262413 | Census (Data) |  |
| `04010e` | 262414 | Census (Troi) |  |
| `04010f` | 262415 | Census (Worf) |  |
| `040110` | 262416 | Census (Beverly) |  |
| `040111` | 262417 | Census (Geordi) |  |
| `040112` | 262418 | Incidental trigger |  |
| `040113` | 262419 | -beamout trigger- | Triggers the emergency beamout conversation (20,6). |
| `040114` | 262420 | Adv. switch - beam | When the cable piece is beamed in, this object is ordered to get itself. It changes all screens to advice 1 ("go to doctor room") except for screen 3, which it changes to 11 ("have Bev use med kit.") |
| `040115` | 262421 | power monitor |  |
| `040116` | 262422 | power monitor |  |
| `040117` | 262423 | -light mask 1- | Right side lights. |
| `040118` | 262424 | -light mask 2- | Left side lights. |
| `040119` | 262425 | power monitor |  |
| `04011a` | 262426 | power monitor |  |
| `04011b` | 262427 | -walker- | This finishes the long walk by returning user control to screens 1,2,3,4, and 6; hailing the ship; and beaming up. |
| `04011c` | 262428 | AS for exit |  |
| `04011d` | 262429 | -- |  |
| `04011e` | 262430 | -probe&jett timer- | This land mine launches the probe escape (if it's still aboard) or sets off the jettison sequence (if not). |

### Amphitheater (lt) (screen 2, `0402`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `040200` | 262656 | trapped woman | This is the injured doctor before the cable is removed, as seen in screen 2, the amphitheater (left). |
| `040201` | 262657 | passage | This passage goes back to the transporter room. |
| `040202` | 262658 | -TS for passage- | Transition square for the passage. |
| `040203` | 262659 | big cable | This is the uncut cable as seen in the distant shot of the amphitheater. There is a different object for it in the close-up view (the upper shaft room, screen 3). Tricorder readings are in conv 8, sit 1. |
| `040204` | 262660 | -TS for doctor- | Transition square for the doctor and the downed cable. |
| `040205` | 262661 | chamber |  |
| `040206` | 262662 | power conduits |  |
| `040207` | 262663 | catwalk |  |
| `040208` | 262664 | -AS for exit- | This transfers the characters to the upper shaft room (screen 3). |
| `040209` | 262665 | power conduits |  |
| `04020a` | 262666 | power conduits |  |
| `04020b` | 262667 | piece of cable | This is the big cable (after being sliced with a phaser) as seen in the distant shot of the amphitheater. There is a different object for it in the close-up view (the upper shaft room, screen 3). |
| `04020c` | 262668 | dead woman | This is the version of the injured doctor that has suffered from overzealous or bloodthirsty away team members. |
| `04020d` | 262669 | -mask- | w4s2msk.spr. Mask of conduits at lower left. |
| `04020e` | 262670 | -mask 1- | w4s2msk1.spr. Mask of catwalk at right. |
| `04020f` | 262671 | big cable | This is the larger hunk of the cable (after it's been cut) as seen in the distant shot of the amphitheater. There is a different object for it in the close-up view (the upper shaft room, screen 3). |
| `040210` | 262672 | injured woman | This is Dr. Benyt after the cable has been removed but before she's been treated by Beverly. |
| `040211` | 262673 | injured woman | This is Dr. Benyt after being freed and treated. |
| `040212` | 262674 | Advice trigger | Doh! This object covers my butt for a line I wrote in Riker's, Worf's and Beverly's advice. The line assumes they've seen Dr. Benyt, but until screen 2, they haven't. This object wakes up those three lines. |
| `040213` | 262675 | Incidental trigger | When the timer runs out, it checks to see if Geordi and Beverly are both present, then resets the timer to 0 and starts conversation 4, situation 6 (an incidental conversation). |
| `040214` | 262676 | -mask 2- | w4s2msk2.spr. Mask of catwalk at left. |
| `040215` | 262677 | -mask 3- | w4s2msk4.spr. Mask of passage wall at left. |
| `040216` | 262678 | -cable mask- |  |
| `040217` | 262679 | -flat cable mask- |  |
| `040218` | 262680 | -AS for passage- | Transition square for the passage. |
| `040219` | 262681 | -- |  |
| `04021a` | 262682 | central shaft | (left) |
| `04021b` | 262683 | central shaft | (right side) |
| `04021c` | 262684 | -probe&jett timer- | This land mine launches the probe escape (if it's still aboard) or sets off the jettison sequence (if not). |
| `04021d` | 262685 | catwalk |  |
| `04021e` | 262686 | catwalk |  |
| `04021f` | 262687 | catwalk |  |
| `040220` | 262688 | catwalk |  |
| `040221` | 262689 | catwalk |  |
| `040222` | 262690 | -tS for beamout- | This exit is only used during the emergency beamout. It takes the team members to the transporter room and beams them out. |

### Upper shaft room (screen 3, `0403`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `040300` | 262912 | piece of cable | This is the cable after it has been cut. USE-ing a tricorder on it will allow the player to beam it away using the transporter panel (screen A). |
| `040301` | 262913 | trapped woman | This is Dr. Benyt before the cable is removed. |
| `040302` | 262914 | injured woman | This is Dr. Benyt after being freed and treated. |
| `040303` | 262915 | TS for amph. left |  |
| `040304` | 262916 | TS for amph. right |  |
| `040305` | 262917 | power conduits |  |
| `040306` | 262918 | central shaft |  |
| `040307` | 262919 | big cable | This is the main part of the cable after it's been cut. |
| `040308` | 262920 | big cable | Big heavy cable. To move it, it must first be cut with a low-power phaser burst. Too high a setting will vaporize the cable and kill the injured doctor. |
| `040309` | 262921 | dead woman | This is the version of the injured doctor that has suffered from overzealous or bloodthirsty away team members. |
| `04030a` | 262922 | next room |  |
| `04030b` | 262923 | -mask for ramp- | This is the mask for the catwalk ramp. |
| `04030c` | 262924 | injured woman | This is Dr. Benyt after the cable is moved. If Crusher uses the medikit on her, she awakens (this object is deactivated and 40302 is activated) and conversation 0 (Doctor Talk) can begin. |
| `04030d` | 262925 | -mask for conduit- |  |
| `04030e` | 262926 | next room |  |
| `04030f` | 262927 | Incidental trigger | When the timer runs out, it checks to see if Data, Worf and Beverly are all present, then resets the timer to 0 and starts conversation 4, situation 4 (an incidental conversation). |
| `040310` | 262928 | -advice enabler- |  |
| `040311` | 262929 | big cable | Piece of cable before it's cut. |
| `040312` | 262930 |  |  |
| `040313` | 262931 | -advice 3/12- | This object, when ordered to get itself, changes the current advice to 3, the screen 5 advice to 12, and all other screen advice to 3. It is triggered when Dr. Benyt is awakened (Bev uses medkit on object 4030C). |
| `040314` | 262932 | -cable state flag- | 0=not cut; 1=cut; 2=cut&beamed. |
| `040315` | 262933 | -medtric/301 user- |  |
| `040316` | 262934 | -medtric/30C user- |  |
| `040317` | 262935 | -medtric/309 user- |  |
| `040318` | 262936 | -medtric/302 user- |  |
| `040319` | 262937 | AS for amph. left |  |
| `04031a` | 262938 | -- |  |
| `04031b` | 262939 | catwalk |  |
| `04031c` | 262940 | -cable mask- |  |
| `04031d` | 262941 | -probe&jett timer- | This land mine launches the probe escape (if it's still aboard) or shuts off its own timer (=0) if not. |
| `04031e` | 262942 |  |  |
| `04031f` | 262943 | -tS for beamout- | This exit is only used during the emergency beamout. It takes the team members to the transporter room and beams them out. |

### Amphitheater (rt) (screen 4, `0404`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `040400` | 263168 | turbolift | This turbolift goes to up to Station Administration (screen 5) or down to engineering (screen 6). When you go to engineering, the -enabler- is used (see -enabler- comments on screen 6). |
| `040401` | 263169 | power conduits |  |
| `040402` | 263170 | next room |  |
| `040403` | 263171 | catwalk |  |
| `040404` | 263172 | central shaft |  |
| `040405` | 263173 | -turbolift tS- |  |
| `040406` | 263174 | -walker- | Step 4 of the long walk. This object walks the team to 040402, then kills itself off. |
| `040407` | 263175 | -exit to doc- | This transition square takes the away team back to screen 3, the room with the injured doctor. |
| `040408` | 263176 | -mask- |  |
| `040409` | 263177 | Incidental trigger | When the timer runs out, it checks to see if Riker, Geordi and Troi are present, then resets the timer to 0 and starts conversation 4, situation 3 (an incidental conversation). |
| `04040a` | 263178 | catwalk |  |
| `04040b` | 263179 | big cable | The cable from screen 3. |
| `04040c` | 263180 | -- |  |
| `04040d` | 263181 | central shaft |  |
| `04040e` | 263182 | -probe&jett timer- | This land mine launches the probe escape (if it's still aboard) or sets off the jettison sequence (if not). |
| `04040f` | 263183 | catwalk |  |
| `040410` | 263184 | -tS for beamout- | This exit is only used during the emergency beamout. It takes the team members to the transporter room and beams them out. |

### Station Admin (screen 5, `0405`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `040500` | 263424 | turbolift | Using the turbolift takes the away team back to the right side of the amphitheater (screen 4) or the engineering level (screen 6).When you go to engineering, the -enabler- is used (see -enabler- comments on screen 6). |
| `040501` | 263425 | control panel | This is the security control panel which will open the secure door in engineering. |
| `040502` | 263426 | control panel | This panel shows the power levels all over the station. It gives information about what's going on. |
| `040503` | 263427 | control panel | This is the life support control panel. USE-ing it brings up the life support panel zoom screen (screen 11). |
| `040504` | 263428 | holotable | This is the large holotable in the foreground of the Station Administration screen. |
| `040505` | 263429 | window | This window (on the left side of the Station Administration screen) looks out over the amphitheater. |
| `040506` | 263430 | window | This window (on the right side of the Station Administration screen) looks out over the amphitheater. |
| `040507` | 263431 | -mask 1- | Mask for holotable. W4S5MSK1.SPR. |
| `040508` | 263432 | -mask 2- | Mask for control panels at near left (downstage). W4S5MSK2.SPR. |
| `040509` | 263433 | -mask 3- | Mask for lockers at rear left. W4S5MSK3.SPR. |
| `04050a` | 263434 | -mask 4- | Mask for control panels at right. W4S5MSK4.SPR. |
| `04050b` | 263435 | Incidental trigger | When the timer runs out, it checks to see if Troi and Worf are both present, then resets the timer to 0 and starts conversation 4, situation 5 (an incidental conversation). |
| `04050c` | 263436 | hologram | This is the hologram of the damaged station. It is activated when Geordi uses the flux router (040701) on the holotable (040504). |
| `04050d` | 263437 | -hologram reflec- | This is tha reflection animation for the hologram. It also is activated when Geordi uses the flux router (040701) on the holotable(040504). |
| `04050e` | 263438 | -life sup panel tS- |  |
| `04050f` | 263439 | -turbolift tS- |  |
| `040510` | 263440 | -mask 5- | Mask for control panels at left rear (upstage). W4S5MSK5.SPR. |
| `040511` | 263441 | -- |  |
| `040512` | 263442 | -- |  |
| `040513` | 263443 | -probe&jett timer- | This land mine launches the probe escape (if it's still aboard) or sets off the jettison sequence (if not). |
| `040514` | 263444 | -tS for beamout- | This exit is only used during the emergency beamout. It takes the team members to the transporter room and beams them out. |

### Lower shaft room (screen 6, `0406`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `040600` | 263680 | turbolift | Using the turbolift takes the away team back to the right side of the amphitheater (screen 4) or Station Administration (screen 5). |
| `040601` | 263681 | -power control- | This is the exit to the power shutoff room (screen 7). |
| `040602` | 263682 | -main engineering- | This is the exit to the power control room (screen 8). |
| `040603` | 263683 | strange machine | This is the Chodak probe. If you come too close or fire a phaser at it, it will open fire on the away team. Otherwise, it just sits here until the power is cut off in screen 7. |
| `040604` | 263684 | -stun zone- | This is the area in which away team members will get stunned if they approach the probe too closely. |
| `040605` | 263685 | engineering lab 4 | This hooks up to -power control-, which sends the team to screen 7. |
| `040606` | 263686 | power conduits |  |
| `040607` | 263687 | power conduits |  |
| `040608` | 263688 | -enabler- | USE-ing this wakes up conversational choices that indicate they've seen the probe and it's still around. GET it if the probe was seen and has left. st0=not seen; st1=seen. |
| `040609` | 263689 | power conduits |  |
| `04060a` | 263690 | Incidental trigger | When the timer runs out, it checks to see if Picard, Riker and Data are all present, then resets the timer to 0 and starts conversation 4, situation 1 (an incidental conversation). |
| `04060b` | 263691 | hole in casing |  |
| `04060c` | 263692 | hull breach |  |
| `04060d` | 263693 | gun port |  |
| `04060e` | 263694 | gun port |  |
| `04060f` | 263695 | gun port |  |
| `040610` | 263696 | gun port |  |
| `040611` | 263697 | core control room | This hooks up to -main engineering-, which sends the team to screen 8. |
| `040612` | 263698 | -rail mask (rt)- |  |
| `040613` | 263699 | -rail mask (lt)- |  |
| `040614` | 263700 | -turbolift tS- |  |
| `040615` | 263701 | -look timer- | The first time the away team enters this room, the active character will look at the probe. Looking at the probe deactivates this object and resets its timer. |
| `040616` | 263702 | -stun zone rear- | This is the area in which away team members will get stunned if they approach the probe too closely. |
| `040617` | 263703 | -core repair- |  |
| `040618` | 263704 | damaged conduit |  |
| `040619` | 263705 | -kill zone- | This is the area in which away team members will get killed if they approach the probe too closely. |
| `04061a` | 263706 | -kill zone rear- | This is the area in which away team members will get killed if they approach the probe too closely. |
| `04061b` | 263707 | turbolift | This is step 2 of the long walk to the transporter. It fakes a turbolift trip by walking to 04061C, then kills itself off. |
| `04061c` | 263708 | tS for "turbolift" | Step 3 of the long walk. This TS activates the walker on screen 4, then switches to screen 4 and kills itself off. |
| `04061d` | 263709 | -main engineering- | This is the exit to the power control room (screen 8). |
| `04061e` | 263710 | -power control- | This is the exit to the power shutoff room (screen 7). |
| `04061f` | 263711 | -LS: Griems dies- |  |
| `040620` | 263712 | -turbolift l,t- | Mask for turbolift rail at left (top part). |
| `040621` | 263713 | -turbolift l,b- | Mask for turbolift rail at left (bottom part). |
| `040622` | 263714 | -turbolift r- | Mask for turbolift rail at right. |
| `040623` | 263715 | damaged conduit |  |
| `040624` | 263716 | -- |  |
| `040625` | 263717 | -probe&jett timer- | This land mine sets itself to 20 seconds (if the probe's still aboard) or sets off the jettison sequence (if not). |

### Engineering (rt) (screen 7, `0407`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `040700` | 263936 | central shaft | This is the exit to the lower shaft room (screen 6). |
| `040701` | 263937 | flux router |  |
| `040702` | 263938 | control panel | This is the emergency power cutoff panel. It will allow a temporary shutdown of the station's power. |
| `040703` | 263939 | equipment cart |  |
| `040704` | 263940 | inverter coupling |  |
| `040705` | 263941 | pulse negator |  |
| `040706` | 263942 | -mask- |  |
| `040707` | 263943 | -mask- |  |
| `040708` | 263944 | wave converter |  |
| `040709` | 263945 | plasma shunt |  |
| `04070a` | 263946 | graviton probe |  |
| `04070b` | 263947 | Incidental trigger | When the timer runs out, it checks to see if Picard, Beverly and Worf are all present, then resets the timer to 0 and starts conversation 4, situation 0 (an incidental conversation). |
| `04070c` | 263948 | door |  |
| `04070d` | 263949 | -advice 8 trigger- | This object, when ordered to get itself, changes all screen advice to 8 (go to central shaft room), except for screen 6 which is changed to advice 13 (repair conduit). |
| `04070e` | 263950 | -advice flag- | This object is in state 0 if the away team folks have not gotten instructions from Dr. Griems (conv 1, sit 5,3; conv 1, sit 7,2). It is in state 1 if they have. |
| `04070f` | 263951 | -lights- |  |
| `040710` | 263952 | control panel | This is a dead control panel in engineering. |
| `040711` | 263953 | -probe hail timer- | When this timer goes off, it triggers conversation 20, situations 0-4 (depending on who's on the bridge). Then it zeroes its timer and deactivates itself. |
| `040712` | 263954 | -walker- | Using this initiates the long walk to the transporter by immediately removing user control, walking to 4070c, activating 4061C & 4061B and removing user control from screens 6,4,3,2 and 1. |
| `040713` | 263955 | -tS for beamout- | This exit is only used during the emergency beamout. It takes the team members to the transporter room and beams them out. |
| `040714` | 263956 | door | This copy of the door is used only during the emergency beamout sequence. |
| `040715` | 263957 | -- |  |
| `040716` | 263958 | -- |  |
| `040717` | 263959 | -probe&jett timer- | This land mine launches the probe escape (if it's still aboard) or sets off the jettison sequence (if not). |
| `040718` | 263960 | -bonus advice- | This fires the anti-probe advice if the "cool" away team is all in room 7. It only fires once, and doesn't care what the advice level is. |

### Engineering (lt) (screen 8, `0408`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `040800` | 264192 | -exit- | This transition square takes the Away Team to screen 6, entrance 1. |
| `040801` | 264193 | control panel | This is the emergency core jettison panel. |
| `040802` | 264194 | Dr. Griems | This is Dr. Griems, the mad scientist who can fix the station. |
| `040803` | 264195 | dead crewman |  |
| `040804` | 264196 | door | This door takes the away team back to the central shaft room (screen 6). |
| `040805` | 264197 | -death checker- | This checks to see if Dr. Griems is still alive, and if so, it causes the active player to talk to him. |
| `040806` | 264198 | -mask- |  |
| `040807` | 264199 | -mask 1- |  |
| `040808` | 264200 | control panel | This is the containment field control panel at which Dr. Griems is working. |
| `040809` | 264201 | -beamout timer- |  |
| `04080a` | 264202 | -lights- |  |
| `04080b` | 264203 | control panel | This is a dead control panel in engineering. |
| `04080c` | 264204 | -mask 2- | Large foreground pipes on the left. |
| `04080d` | 264205 | -mask 3- | Large foreground pipes on the right. |
| `04080e` | 264206 | -Griems timer- | This timer fires the Griems jettison conversation. |
| `04080f` | 264207 | -- |  |
| `040810` | 264208 | JETTISON TESTER |  |
| `040811` | 264209 | -- |  |
| `040812` | 264210 | control panel | This is a dead control panel in engineering. |

### -Triggers & Flags- (screen 9, `0409`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `040900` | 264448 | -Life Support Fail- |  |
| `040901` | 264449 | -jettison/beamout- | This takes care of the core jettison (GET). |
| `040902` | 264450 | -core repair- |  |
| `040903` | 264451 | -adviser- |  |
| `040904` | 264452 | -cable cut?- |  |
| `040905` | 264453 | -cable tricorder?- |  |
| `040906` | 264454 | -cable beamed?- |  |
| `040907` | 264455 | -Benyt cured?- |  |
| `040908` | 264456 | -LS seen?- |  |
| `040909` | 264457 | -Got code?- |  |
| `04090a` | 264458 | -LS stable?- |  |
| `04090b` | 264459 | -probe gone?- |  |
| `04090c` | 264460 | -Griems talked?- |  |
| `04090d` | 264461 | -Have tools?- |  |
| `04090e` | 264462 | -probe exit- |  |
| `04090f` | 264463 | -Benyt dies- |  |
| `040910` | 264464 | -Looked at Benyt?- |  |
| `040911` | 264465 | -LS fails- |  |
| `040912` | 264466 | -final advice- |  |
| `040913` | 264467 | -cable beamed- |  |
| `040914` | 264468 | -FINISH: good- | Trigger 85 |
| `040915` | 264469 | -FINISH: okay- | Trigger 84 |
| `040916` | 264470 | -FINISH: bad- | Trigger 83 |
| `040917` | 264471 | containment field | This object represents a general tricordre reading on the station's containment field. |
| `040918` | 264472 | -beam talk?- |  |
| `040919` | 264473 | -Whodunit flag- |  |
| `04091a` | 264474 | -- |  |

### Transporter panel (screen 10, `040a`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `040a00` | 264704 | Exit | Click here to leave the transporter panel. |
| `040a01` | 264705 | lock-on |  |
| `040a02` | 264706 | energize |  |
| `040a03` | 264707 | view station |  |
| `040a04` | 264708 |  | Rotating image of the station. |
| `040a05` | 264709 | Exit | Click here to leave the transporter panel. |
| `040a06` | 264710 | Exit | Click here to leave the transporter panel. |
| `040a07` | 264711 | Exit | Click here to leave the transporter panel. |
| `040a08` | 264712 | lock-on |  |
| `040a09` | 264713 | energize |  |
| `040a0a` | 264714 | -post-probe jett- | This 20-second land mine sets off the jettison sequence. |

### Life support panel (screen 11, `040b`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `040b00` | 264960 | Exit | Click here to leave the life support panel. |
| `040b01` | 264961 | status | This button brings up a quick status report on the station's life support systems. |
| `040b02` | 264962 | emergency systems |  |
| `040b03` | 264963 | shutdown |  |
| `040b04` | 264964 | power redirect |  |
| `040b05` | 264965 | -button flag- | 0: button up 1: button down |
| `040b06` | 264966 | -advice 5 trigger- | This object, when ordered to get itself, changes all screen advice to 5 (go to Engineering [right]) except for screen 7, which gets changed to advice 14 (shut off power to the probe). |
| `040b07` | 264967 | Exit | Click here to leave the life support panel. |
| `040b08` | 264968 | Exit | Click here to leave the life support panel. |
| `040b09` | 264969 | Exit | Click here to leave the life support panel. |
| `040b0a` | 264970 | -comment timer- |  |
| `040b0b` | 264971 | status | This button brings up a quick status report on the station's life support systems. |
| `040b0c` | 264972 | -post-probe jett- | This 20-second land mine sets off the jettison sequence. |

### Power shutoff panel (screen 12, `040c`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `040c00` | 265216 | Exit | Click here to leave the power shutoff panel. |
| `040c01` | 265217 | temporary shutdown |  |
| `040c02` | 265218 | group 1 | This is the button for shutting off power to conduit group 1. Doing so will bring up a warning (which the player can ignore) saying that various important systems will be off-line. |
| `040c03` | 265219 | group 2 | This is the button for shutting off power to conduit group 2. Doing so will bring up a warning (which the player can ignore) saying that various important systems will be off-line. |
| `040c04` | 265220 | group 3 | This is for shutting off power to conduit group 3. It uses 40C08 (probe exit), which takes care of the probe's exit. |
| `040c05` | 265221 | group 4 | This is the button for shutting off power to conduit group 4. Doing so will bring up a warning (which the player can ignore) saying that various important systems will be off-line. |
| `040c06` | 265222 | conduit status |  |
| `040c07` | 265223 | -advice 6 trigger- | This object, when ordered to get itself, changes all screen advice to 6 (go to Engineering [left]), except for screen 8 which is changed to advice 16 (talk to Griems with Geordi or Troi). |
| `040c08` | 265224 | -probe exit- | This object returns to scr 7, starts the probe exit conv. (20, 0-4) by activating 40711, deactivates the probe (40603), activates the breach (4060C), activates the post-probe conv. (4060A), sets the probe exit flag (4090B) and uses the adviser (40903). |
| `040c09` | 265225 | Exit | Click here to leave the power shutoff panel. |
| `040c0a` | 265226 | Exit | Click here to leave the power shutoff panel. |
| `040c0b` | 265227 | Exit | Click here to leave the power shutoff panel. |
| `040c0c` | 265228 | temporary shutdown |  |
| `040c0d` | 265229 | -probe exit timer- |  |
| `040c0e` | 265230 | -button popper- | This resets the buttons sprites. |
| `040c0f` | 265231 |  |  |
| `040c10` | 265232 |  |  |

### Core jettison panel (screen 13, `040d`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `040d00` | 265472 | Exit | Click here to leave the core jettison panel. |
| `040d01` | 265473 | touchbar | When used: state=1, activate Griems timer, go to scr 8; Griems timer sets bar timer & comes back (after conv 13,0); bar timer uses this again; fires 16 and sets beamout timer; ends by shifting to scr 8. |
| `040d02` | 265474 | Exit | Click here to leave the core jettison panel. |
| `040d03` | 265475 | Exit | Click here to leave the core jettison panel. |
| `040d04` | 265476 | Exit | Click here to leave the core jettison panel. |
| `040d05` | 265477 | core jettison |  |
| `040d06` | 265478 | -look timer- | This timer forces a look at the touch bar, which informs the player what will happen if they press it. It then deactivates itself and resets its timer. |
| `040d07` | 265479 | -bar timer- |  |
| `040d08` | 265480 | JETTISON TESTER |  |
| `040d09` | 265481 | -post-probe jett- | This 20-second land mine sets off the jettison sequence. |
| `040d0a` | 265482 | -Told Griems?- | The state of this object shows whether or not the player has mentioned jettisoning the core to Dr. Griems. |

<a id="world-5"></a>

## World 5 (`05`): Frigis (Shonoisho Epsilon VI)

### Twin Pyramids (screen 1, `0501`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `050100` | 327936 | Chancellor Laraq | This is the Laraq who stands waiting when you beam in. |
| `050101` | 327937 | doorway | This is a CLOSED door into the Chanters' temple. |
| `050102` | 327938 | TS-Doorway | This is a transition square for a closed door into the Chanters' temple. |
| `050103` | 327939 | mask-door |  |
| `050104` | 327940 | desert |  |
| `050105` | 327941 | volcanoes |  |
| `050106` | 327942 | glowing ovoid | Glowing ovoid object when it's ON. |
| `050107` | 327943 | doorway | This is an OPEN doorway. |
| `050108` | 327944 | TS-doorway | This is a transition square to an open doorway that leads into the Chanter temple. |
| `050109` | 327945 | glowing ovoid |  |
| `05010a` | 327946 | pyramid |  |
| `05010b` | 327947 | TS-doorway OQ | This is a transition square to an open doorway into the Questers' temple. It activates Madia and changes her bitmap index to 0 (fade in). |
| `05010c` | 327948 | Chancellor Laraq | This is the Laraq who gives you the Garidian/Chodak dictionary. |
| `05010d` | 327949 | pyramid |  |
| `05010e` | 327950 | TS-Doorway CQ | This is a transition square to a closed doorway into the Questers' temple. |
| `05010f` | 327951 | mask-rock |  |
| `050110` | 327952 | mask-pyramid |  |
| `050111` | 327953 | TS-Screen 2 |  |
| `050112` | 327954 | pyramid |  |
| `050113` | 327955 | pyramid |  |
| `050114` | 327956 | isolinear rod |  |
| `050115` | 327957 | magic rock |  |
| `050116` | 327958 | rod programmer |  |
| `050117` | 327959 | -pyramid |  |
| `050118` | 327960 | \*Welcome |  |
| `050119` | 327961 | \*\*FINISH - GOOD |  |
| `05011a` | 327962 | TS-doorway | This is a transition square to an open doorway into the Questers' temple. It does not activate Madia. |
| `05011b` | 327963 | doorway | This is an OPEN doorway leading to the Questers' temple with Madia not active. |
| `05011c` | 327964 | ts-Pyramid |  |
| `05011d` | 327965 | [timer 3-Screen 6] |  |
| `05011e` | 327966 | [anim-transporter] |  |
| `05011f` | 327967 | [timer-deact Laraq] |  |
| `050120` | 327968 | [timer-Laraq talk] |  |
| `050121` | 327969 | [mask-small pyramd] |  |
| `050122` | 327970 | ts-Pyramid 2 |  |
| `050123` | 327971 | -empty |  |
| `050124` | 327972 | \*\* FINISH - BAD |  |
| `050125` | 327973 | -Place Holder | Place holder for the object states in Laraq conv. |
| `050126` | 327974 | ovoid | Ovoid with power OFF. (Madia's pyramid) |
| `050127` | 327975 | ovoid | Ovoid with power OFF. (Stambly's pyramid) |
| `050128` | 327976 | -empty |  |
| `050129` | 327977 | \*\*larag 2nd visit |  |
| `05012a` | 327978 | as-open chanter |  |
| `05012b` | 327979 | as-close chanter |  |
| `05012c` | 327980 | as-open |  |
| `05012d` | 327981 | as-close |  |
| `05012e` | 327982 | data crystal |  |
| `05012f` | 327983 | \*Tech/Society Flag |  |
| `050130` | 327984 | \*Close Doors |  |
| `050131` | 327985 | close door |  |

### Far Away Pyramid (screen 2, `0502`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `050200` | 328192 | pyramid |  |
| `050201` | 328193 | TS-Doorway | This is a transition square to a closed doorway. |
| `050202` | 328194 | pyramid |  |
| `050203` | 328195 | TS-doorway | This is a transition square for an open doorway. |
| `050204` | 328196 | landing area |  |
| `050205` | 328197 | glowing ovoid | Glowing ovoid object when it's ON. |
| `050206` | 328198 | steam |  |
| `050207` | 328199 | steam |  |
| `050208` | 328200 | mask-rock1 |  |
| `050209` | 328201 | TS-Screen 1 |  |
| `05020a` | 328202 | mask-rock2 |  |
| `05020b` | 328203 | mask-rock3 |  |
| `05020c` | 328204 | [anim-transporter] |  |
| `05020d` | 328205 | [timer 1-Screen 7] |  |
| `05020e` | 328206 | -pyramid |  |
| `05020f` | 328207 | ovoid | Ovoid with power OFF. (Nachyl's pyramid) |
| `050210` | 328208 | \*\*Pod Counter |  |
| `050211` | 328209 | pod |  |
| `050212` | 328210 | \*pod stage one |  |
| `050213` | 328211 | ts-pod |  |

### Discipline Temple (screen 3, `0503`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `050300` | 328448 | transporter pad |  |
| `050301` | 328449 | TS-Doorway |  |
| `050302` | 328450 | Madia |  |
| `050303` | 328451 | force field |  |
| `050304` | 328452 | device | Using the Orchestrion #2 (5060E) will beam the away team to screen #4. |
| `050305` | 328453 | TS-Device |  |
| `050306` | 328454 | [timer-Screen 4] |  |
| `050307` | 328455 | mask-pillar1 |  |
| `050308` | 328456 | doorway |  |
| `050309` | 328457 | [timer-futility] |  |
| `05030a` | 328458 | mask-pillar2 |  |
| `05030b` | 328459 | mask-pillar3 |  |
| `05030c` | 328460 | mask-pillar4 |  |
| `05030d` | 328461 | [timer-Madiaarmsup] | This is the animation of Madia fading away. |
| `05030e` | 328462 | [mask-force field] |  |
| `05030f` | 328463 | transporter pad |  |
| `050310` | 328464 | [timer-Madia talk] |  |
| `050311` | 328465 | [timer-watch] |  |
| `050312` | 328466 | ts-Transporter Pad |  |
| `050313` | 328467 | [timer 4-fade out] |  |
| `050314` | 328468 | [anim-lightning] |  |
| `050315` | 328469 | [timer-endlghtning] |  |
| `050316` | 328470 | Welcome |  |
| `050317` | 328471 | \*\*get staff |  |
| `050318` | 328472 | \*Wrong Melody |  |

### Floor Puzzle (screen 4, `0504`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `050400` | 328704 | niche |  |
| `050401` | 328705 | door |  |
| `050402` | 328706 | TS-Transporter |  |
| `050403` | 328707 | transporter pad |  |
| `050404` | 328708 | Blue Door Anim | Animation of the door opening with the blue talisman. |
| `050405` | 328709 | AS-Floor Tile |  |
| `050406` | 328710 | floor tile 06- |  |
| `050407` | 328711 | AS-Floor Tile |  |
| `050408` | 328712 | floor tile 08- |  |
| `050409` | 328713 | AS-Floor Tile |  |
| `05040a` | 328714 | floor tile 0A- |  |
| `05040b` | 328715 | AS-Floor Tile |  |
| `05040c` | 328716 | floor tile 0C- |  |
| `05040d` | 328717 | AS-Floor Tile |  |
| `05040e` | 328718 | floor tile 0E- |  |
| `05040f` | 328719 | AS-Floor Tile |  |
| `050410` | 328720 | floor tile 10- |  |
| `050411` | 328721 | AS-Floor Tile |  |
| `050412` | 328722 | floor tile 12- |  |
| `050413` | 328723 | AS-Floor Tile |  |
| `050414` | 328724 | floor tile 14- |  |
| `050415` | 328725 | AS-Floor Tile |  |
| `050416` | 328726 | floor tile 16- |  |
| `050417` | 328727 | AS-Floor Tile |  |
| `050418` | 328728 | floor tile 18- |  |
| `050419` | 328729 | AS-Floor Tile |  |
| `05041a` | 328730 | floor tile 1A- |  |
| `05041b` | 328731 | AS-Floor Tile |  |
| `05041c` | 328732 | floor tile 1C- |  |
| `05041d` | 328733 | AS-Floor Tile |  |
| `05041e` | 328734 | floor tile 1E- |  |
| `05041f` | 328735 | AS-Floor Tile |  |
| `050420` | 328736 | floor tile 20- |  |
| `050421` | 328737 | AS-Floor Tile |  |
| `050422` | 328738 | floor tile 22- |  |
| `050423` | 328739 | AS-Floor Tile |  |
| `050424` | 328740 | floor tile 24- |  |
| `050425` | 328741 | AS-Floor Tile |  |
| `050426` | 328742 | floor tile 26- |  |
| `050427` | 328743 | AS-Floor Tile |  |
| `050428` | 328744 | floor tile 28- |  |
| `050429` | 328745 | AS-Floor Tile |  |
| `05042a` | 328746 | floor tile 2A- |  |
| `05042b` | 328747 | AS-Floor Tile |  |
| `05042c` | 328748 | floor Tile 2C- |  |
| `05042d` | 328749 | AS-Floor Tile |  |
| `05042e` | 328750 | floor tile 2E- |  |
| `05042f` | 328751 | AS-Floor Tile |  |
| `050430` | 328752 | floor tile 30- |  |
| `050431` | 328753 | Go to screen 5 |  |
| `050432` | 328754 | mask 1 |  |
| `050433` | 328755 | mask 2 |  |
| `050434` | 328756 | touchpad |  |
| `050435` | 328757 | mask 3 |  |
| `050436` | 328758 | mask 4 |  |
| `050437` | 328759 | mask 5 |  |
| `050438` | 328760 | mask 6 |  |
| `050439` | 328761 | screen start | screen start |
| `05043a` | 328762 | screen start 2 | screen start 2 |
| `05043b` | 328763 | device | Using the Orchestrion #2 (5060E) will beam the away team to screen #3. |
| `05043c` | 328764 | abyss |  |
| `05043d` | 328765 | Yellow Door Anim | Animation of the door opening with the yellow animation. |
| `05043e` | 328766 | \*Clear 1 | This clears the pattern #1. |
| `05043f` | 328767 | \*Clear 2 | This clears the pattern #2. |
| `050440` | 328768 | \*Clear 3 | This clears the pattern #3. |
| `050441` | 328769 | \*Clear 4 | This clears the pattern #4. |
| `050442` | 328770 | \*Clear 5 | This clears the pattern #5. |
| `050443` | 328771 | \*\*Current Pattern | All this pattern does is store the current pattern. |
| `050444` | 328772 | \*Clear Current | This object will clear the tiles in the current pattern. |
| `050445` | 328773 | \*Insert 1 | Using this object will insert the first pattern. |
| `050446` | 328774 | \*Insert 2 | Using this object will insert the second pattern. |
| `050447` | 328775 | \*Insert 3 | Using this object will insert the third pattern. |
| `050448` | 328776 | \*Insert 4 | Using this object will insert the forth pattern. |
| `050449` | 328777 | \*Insert 5 | Using this object will insert the fifth pattern. |
| `05044a` | 328778 | orchestrion |  |
| `05044b` | 328779 | orchestrion |  |
| `05044c` | 328780 | orchestrion |  |
| `05044d` | 328781 | orchestrion |  |
| `05044e` | 328782 | \*point 2 | This is the point you to be standing at to grab orch 2. |
| `05044f` | 328783 | \*point 3 | This is the point you to be standing at to grab orch 3. |
| `050450` | 328784 | \*point 4 | This is the point you to be standing at to grab orch 4. |
| `050451` | 328785 | \*point 5 | This is the point you to be standing at to grab orch 5. |
| `050452` | 328786 | AS-Advice Change | The advice changes to tell the player to open the door. |
| `050453` | 328787 | \*Open Door |  |
| `050454` | 328788 | \*\*Get talis |  |
| `050455` | 328789 | light 1 |  |
| `050456` | 328790 | light 2 |  |
| `050457` | 328791 | light 3 |  |
| `050458` | 328792 | light 4 |  |
| `050459` | 328793 | \*Advice 17 |  |

### 5th Scroll Room (screen 5, `0505`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `050500` | 328960 | TS-Doorway |  |
| `050501` | 328961 | doorway |  |
| `050502` | 328962 | manuscript |  |
| `050503` | 328963 | red light |  |
| `050504` | 328964 | TS-manuscript |  |
| `050505` | 328965 | TS-device |  |
| `050506` | 328966 | [red light] |  |
| `050507` | 328967 | [mask-pipe gas] |  |
| `050508` | 328968 | mask-doorpath |  |
| `050509` | 328969 | mask-greencrystal |  |
| `05050a` | 328970 | [anim-manuscript] |  |
| `05050b` | 328971 | manuscript |  |
| `05050c` | 328972 | green crystal |  |
| `05050d` | 328973 | green crystal |  |
| `05050e` | 328974 | green crystal |  |
| `05050f` | 328975 | green crystal |  |
| `050510` | 328976 | pipe |  |
| `050511` | 328977 | \*\*good finish |  |
| `050512` | 328978 | \*\*bad finish |  |
| `050513` | 328979 | \*\*manuscript |  |
| `050514` | 328980 | \*Advice |  |
| `050515` | 328981 | \*Remove Inv. |  |

### Chanter Temple (screen 6, `0506`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `050600` | 329216 | TS-Doorway |  |
| `050601` | 329217 | Stamblyr |  |
| `050602` | 329218 | instrument |  |
| `050603` | 329219 | golden ring |  |
| `050604` | 329220 | pluvoids |  |
| `050605` | 329221 | golden ring |  |
| `050606` | 329222 | golden ring |  |
| `050607` | 329223 | golden ring |  |
| `050608` | 329224 | doorway |  |
| `050609` | 329225 | ts-Stamblyr |  |
| `05060a` | 329226 | instrument |  |
| `05060b` | 329227 | TS-Doorway |  |
| `05060c` | 329228 | doorway |  |
| `05060d` | 329229 | orchestrion | This music box plays "The Futility of Wisdom." |
| `05060e` | 329230 | orchestrion | This music box plays "Traveling Music." |
| `05060f` | 329231 | orchestrion | This music box plays "Watch Your Step." |
| `050610` | 329232 | timer 1 |  |
| `050611` | 329233 | timer 2 |  |
| `050612` | 329234 | [mask of synth part |  |
| `050613` | 329235 | timer 3 |  |
| `050614` | 329236 | timer 4 |  |
| `050615` | 329237 | timer 5 |  |
| `050616` | 329238 | timer 6 |  |
| `050617` | 329239 | timer 7 |  |
| `050618` | 329240 | timer 8 |  |
| `050619` | 329241 | timer 9 |  |
| `05061a` | 329242 | timer 10 |  |
| `05061b` | 329243 | timer 11 |  |
| `05061c` | 329244 | timer 12 |  |
| `05061d` | 329245 | timer 13 |  |
| `05061e` | 329246 | timer 14 |  |
| `05061f` | 329247 | soloists |  |
| `050620` | 329248 | [timer-travlmusic6] |  |
| `050621` | 329249 | [timer-travlmusic2] |  |
| `050622` | 329250 | [timer-synth6] |  |
| `050623` | 329251 | [timer-synth2] |  |
| `050624` | 329252 | Stamblyr | A walkable sprite of stamblyr. |
| `050625` | 329253 | Hello |  |
| `050626` | 329254 | Timer 1 |  |
| `050627` | 329255 | \*\*Test |  |
| `050628` | 329256 | testing walking |  |
| `050629` | 329257 | Destination |  |
| `05062a` | 329258 | Stamblyr | A sprite of stamblyr at the instrument. |
| `05062b` | 329259 | Orchestrion Inv. | This object determines which of the two orchestrions the away team has. State 0 = none; 1 = futility of wisdom; 2 = watch your step; 3 = both. Screen 4 will use this object to determine which advice to give. |
| `05062c` | 329260 | Got Wisdom | Changes states for object 5062B. If away team already has the "Watch your steps", state = 3; else state = 1. |
| `05062d` | 329261 | Got Watch | Changes states for object 5062B. If away team already has the "Futility of Wisdom", state = 3; else state = 2. |
| `05062e` | 329262 | -empty |  |
| `05062f` | 329263 | Stambly Walking |  |
| `050630` | 329264 | TS-Anim Trigger |  |
| `050631` | 329265 | Who is the Fixer | This object keeps tract of who fixed the instrument. Data - state = 2, La Forge - state = 6 |
| `050632` | 329266 | Animation Trigger |  |
| `050633` | 329267 | Thank you | This is where Data/La Forge thanks Stambly for playing the instrument. And Stambly gives the away team a orchestrion. |
| `050634` | 329268 | hole |  |
| `050635` | 329269 | broken instrument | Using this object will wake up conversations reguarding the non-functioning instrument. |
| `050636` | 329270 | \*Test |  |

### Seeker Temple (screen 7, `0507`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `050700` | 329472 | \* Welcome |  |
| `050701` | 329473 | ts-doorway |  |
| `050702` | 329474 | door | This is the plain old door you see before you know it's the Door of Enlightenment. |
| `050703` | 329475 | Nachyl |  |
| `050704` | 329476 | vault |  |
| `050705` | 329477 | -empty |  |
| `050706` | 329478 | arch |  |
| `050707` | 329479 | vault |  |
| `050708` | 329480 | -empty |  |
| `050709` | 329481 | -empty |  |
| `05070a` | 329482 | -empty |  |
| `05070b` | 329483 | -empty |  |
| `05070c` | 329484 | door | This is the Door of Enlightenment (closed). |
| `05070d` | 329485 | sculpture |  |
| `05070e` | 329486 | Gatekeeper |  |
| `05070f` | 329487 | doorway |  |
| `050710` | 329488 | -empty |  |
| `050711` | 329489 | [mask-blue room] | This mask becomes active after the player answers all the Gatekeeper's questions and the Door of Enlightenment opens. |
| `050712` | 329490 | -empty |  |
| `050713` | 329491 | TS-gatekeeper |  |
| `050714` | 329492 | door |  |
| `050715` | 329493 | -empty |  |
| `050716` | 329494 | -empty |  |
| `050717` | 329495 | -empty |  |
| `050718` | 329496 | -empty |  |
| `050719` | 329497 | -empty |  |
| `05071a` | 329498 | -empty |  |
| `05071b` | 329499 | [key timer] |  |
| `05071c` | 329500 | ts-Vault |  |
| `05071d` | 329501 | TS-vault |  |
| `05071e` | 329502 | Aelont | Aelont after he has been freed from the stasis field. |
| `05071f` | 329503 | \*get key |  |
| `050720` | 329504 | \*close vault |  |

### \* Advise (screen 8, `0508`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `050800` | 329728 | Advisor |  |
| `050801` | 329729 | -Laraq Conv Flag\* |  |
| `050802` | 329730 | -Sect Leader Flag\* |  |
| `050803` | 329731 | -Screen 10 Flag\* |  |
| `050804` | 329732 | -2-3 Wrong Ans Flag |  |
| `050805` | 329733 | -Right Ans Flag\* |  |
| `050806` | 329734 | -Screen 9 Flag |  |
| `050807` | 329735 | -Stasis/Sign Flag |  |
| `050808` | 329736 | -Translation Flag |  |
| `050809` | 329737 | -Tricorder Sign Fla |  |
| `05080a` | 329738 | -Use Instrument Fla |  |
| `05080b` | 329739 | -Talk to Aelont Fla |  |
| `05080c` | 329740 | -Open Vault Flag |  |
| `05080d` | 329741 | -Force Field Flag |  |
| `05080e` | 329742 | -Get Orch Flag |  |
| `05080f` | 329743 | -Screen 4 Flag |  |
| `050810` | 329744 | Touchpad Flag |  |
| `050811` | 329745 | 2nd Orch Flag |  |
| `050812` | 329746 | -Finish Puzzle Flag |  |
| `050813` | 329747 | -Screen 5 Flag |  |
| `050814` | 329748 | 5th Scroll Flag |  |
| `050815` | 329749 | -empty |  |
| `050816` | 329750 | Stambly Flag |  |
| `050817` | 329751 | Madia Flag |  |
| `050818` | 329752 | Nachyl Flag |  |
| `050819` | 329753 | Sect Leader Flag |  |
| `05081a` | 329754 |  |  |

### Control Panel (screen 9, `0509`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `050900` | 329984 | TS-Control Panel |  |
| `050901` | 329985 | [mask-pipe] |  |
| `050902` | 329986 | \*free aelont cheat |  |
| `050903` | 329987 | sign | This is the sign before Laraq gives you the translator. |
| `050904` | 329988 | sign | This is the sign after Laraq gives the away team the translator. |
| `050905` | 329989 | ts-walk stasis |  |
| `050906` | 329990 | TS-instruments |  |
| `050907` | 329991 | doorway |  |
| `050908` | 329992 | TS-talk to Aelont |  |
| `050909` | 329993 | stasis field |  |
| `05090a` | 329994 | Aelont |  |
| `05090b` | 329995 | TS-doorway |  |
| `05090c` | 329996 | -empty |  |
| `05090d` | 329997 | mask-entrance |  |
| `05090e` | 329998 | mask-rock |  |
| `05090f` | 329999 | thermacode key |  |
| `050910` | 330000 | stasis field |  |
| `050911` | 330001 | panel |  |
| `050912` | 330002 | TS-instruments |  |
| `050913` | 330003 | [timer-free Aelont] |  |
| `050914` | 330004 | [anim-free Aelont] |  |
| `050915` | 330005 | \*Set Aelont Anim. |  |
| `050916` | 330006 | \*Aelont Anim Timer |  |
| `050917` | 330007 | \*look at sign | Will wake up conversations when someone looks at the sign. |
| `050918` | 330008 | TS-Control Panel |  |
| `050919` | 330009 | \*Warning |  |
| `05091a` | 330010 | \* Advice setup |  |
| `05091b` | 330011 | \*Aelont Off |  |
| `05091c` | 330012 | \*Setup S/S Advice |  |

### Gatekeeper (screen 10, `050a`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `050a00` | 330240 | TS-doorway | This is the transition square that goes through the blue door into Screen 9. |
| `050a01` | 330241 | [timer-gatetalk] |  |
| `050a02` | 330242 | TS-interrogatory |  |
| `050a03` | 330243 | door | This is the door that forces you to walk to the Gatekeeper. It gets deactivated after you answer the questions correctly. |
| `050a04` | 330244 | AS-gatekeepeer |  |
| `050a05` | 330245 | sculpture |  |
| `050a06` | 330246 | -empty |  |
| `050a07` | 330247 | TS-screen 7 |  |
| `050a08` | 330248 | [mask-pillar] |  |
| `050a09` | 330249 | [mask-door] |  |
| `050a0a` | 330250 | -door | This is the door with the true transition square that lets you walk all the way through to Screen 9. It gets activated after you correctly answer the Gatekeeper's questions. |
| `050a0b` | 330251 | door | This is the plain old door you see before you know it's the Door of Enlightenment. |
| `050a0c` | 330252 | Hall of Triumph |  |
| `050a0d` | 330253 | TS-Door |  |
| `050a0e` | 330254 | [timer-punish] |  |
| `050a0f` | 330255 | [timer-eye zap] |  |
| `050a10` | 330256 | [timer-sleep] |  |
| `050a11` | 330257 | -empty |  |
| `050a12` | 330258 | [anim-Gatekeeper] |  |
| `050a13` | 330259 | Gatekeeper |  |
| `050a14` | 330260 | -Incorrect Response | The object state is used to keep track of how many wrong answers the player gave to the gatekeeper. |
| `050a15` | 330261 | -Last Question |  |
| `050a16` | 330262 | -Ask Question |  |
| `050a17` | 330263 | door |  |
| `050a18` | 330264 | ts-Eye Beam |  |
| `050a19` | 330265 | door |  |
| `050a1a` | 330266 | \*Invalid path | Turn the polypath in front of the door invalid. Does this the very first time the player enters the room. This is a one time deal. |

### (no name) (screen 11, `050b`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `050b00` | 330496 | Exit |  |
| `050b01` | 330497 | button |  |
| `050b02` | 330498 | transporter pad |  |
| `050b03` | 330499 | receptacle |  |
| `050b04` | 330500 | TS-DOOR |  |
| `050b05` | 330501 | touchpad |  |

### Touchpad (screen 12, `050c`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `050c00` | 330752 | exit |  |
| `050c01` | 330753 | exit |  |
| `050c02` | 330754 | button | This is button #1. |
| `050c03` | 330755 | button | This is button #2. |
| `050c04` | 330756 | button | This is button #3. |
| `050c05` | 330757 | button | This is button #4. |
| `050c06` | 330758 | button | This is button #5. |
| `050c07` | 330759 | button | This is button #6. |
| `050c08` | 330760 | button | This is button #7. |
| `050c09` | 330761 | button | This is button #8. |
| `050c0a` | 330762 | button | This is button #9. |
| `050c0b` | 330763 | button | This is button #10. |
| `050c0c` | 330764 | button | This is button #11. |
| `050c0d` | 330765 | button | This is button #12. |
| `050c0e` | 330766 | button | This is button #13. |
| `050c0f` | 330767 | button | This is button #14. |
| `050c10` | 330768 | button | This is button #15. |
| `050c11` | 330769 | button | This is button #16. |
| `050c12` | 330770 | button | This is button #17. |
| `050c13` | 330771 | button | This is button #18. |
| `050c14` | 330772 | button | This is button #19. |
| `050c15` | 330773 | button | This is button #20. |
| `050c16` | 330774 | button | This is button #21. |
| `050c17` | 330775 | button | This is button #22. |
| `050c18` | 330776 | Buttons |  |

### Zoom-In Vault (screen 13, `050d`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `050d00` | 331008 | Item Limit | This item will keep track if the user reach the limit for taking items out of the vault. Object state 0 = no (allow user to take more items); 1 = yes (user can not take more items). |
| `050d01` | 331009 | Keeping Tab | This object keeps tab of how many items the user already took. |
| `050d02` | 331010 | Add | This object adds to the 'keeping tab' object (50d01). |
| `050d03` | 331011 | Subtract | This object subtract from object 'keeping tab' (50d01). |
| `050d04` | 331012 | vault |  |
| `050d05` | 331013 | exit |  |
| `050d06` | 331014 | talisman | The correct talisman that will open the door in screen 4 without burning the 5th scroll. |
| `050d07` | 331015 | talisman | The wrong talisman that will open the door in screen 4 and also burn the 5th scroll. |
| `050d08` | 331016 | staff | The spectre of light. |
| `050d09` | 331017 | golden ring |  |
| `050d0a` | 331018 | device |  |
| `050d0b` | 331019 | stasis jar |  |
| `050d0c` | 331020 | staff |  |
| `050d0d` | 331021 | statuette |  |

<a id="world-6"></a>

## World 6 (`06`): Unity Device

### Exterior bay (screen 1, `0601`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `060100` | 393472 | moon |  |
| `060101` | 393473 | magic wand |  |
| `060102` | 393474 | shuttlecraft |  |
| `060103` | 393475 | falls |  |
| `060104` | 393476 | mask |  |
| `060105` | 393477 | moon ts |  |
| `060106` | 393478 | TS-chodak shuttle |  |
| `060107` | 393479 | interior bay |  |
| `060108` | 393480 | screen startup |  |
| `060109` | 393481 | shuttle | chodak shuttle |
| `06010a` | 393482 | TS-interior bay |  |
| `06010b` | 393483 | advice timer |  |
| `06010c` | 393484 | Chodak shuttle -ts |  |

### Interior bay (screen 2, `0602`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `060200` | 393728 | TS-exterior bay |  |
| `060201` | 393729 | alien device |  |
| `060202` | 393730 | transporter |  |
| `060203` | 393731 | exterior bay |  |
| `060204` | 393732 | TS - transporter |  |
| `060205` | 393733 | AS-Transporter Pad |  |
| `060206` | 393734 | Mask - tube | Mask for fluid tube |
| `060207` | 393735 | Mask - entry | Mask for entryway |
| `060208` | 393736 | fluid |  |
| `060209` | 393737 | pipes |  |
| `06020a` | 393738 | lights |  |
| `06020b` | 393739 | trans |  |
| `06020f` | 393743 | pipe timer |  |
| `060210` | 393744 | shuttle | garidian shuttle |
| `060211` | 393745 | Ts-Garid shuttle |  |
| `060213` | 393747 | beam data away |  |
| `060214` | 393748 | beam worf away |  |
| `060215` | 393749 | beam butler away |  |
| `060216` | 393750 | screen startup |  |
| `060217` | 393751 | AS - Trans. Warning |  |
| `060218` | 393752 | AS - Trans. Warning |  |
| `060219` | 393753 | AS - Trans. Warning |  |

### Receiving transport (screen 3, `0603`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `060300` | 393984 | left |  |
| `060301` | 393985 | TS-Opening to left |  |
| `060302` | 393986 | mask - tube door |  |
| `060303` | 393987 | transporter |  |
| `060304` | 393988 | whereisawayteamstat |  |
| `060305` | 393989 | panel |  |
| `060306` | 393990 | glow |  |
| `060307` | 393991 | tube |  |
| `060308` | 393992 | AS - glow |  |
| `060309` | 393993 | screen startup |  |
| `06030a` | 393994 | mask-transporter lf |  |
| `06030b` | 393995 | transporter-ts |  |

### UD shuttle dock (screen 4, `0604`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `060400` | 394240 | shuttle |  |
| `060401` | 394241 | TS-Shuttle |  |
| `060402` | 394242 | Admiral Brodnack |  |
| `060403` | 394243 | Pentara in shuttle | 0 means Pentara not in shuttle. 1 means Pentara is in shuttle. |
| `060404` | 394244 | Brodnack in shuttle | 0 means Brodnack not in shuttle. 1 means Brodnack is in shuttle. |
| `060405` | 394245 | Captain Pentara |  |
| `060406` | 394246 | bars mask 2 |  |
| `060408` | 394248 | startup obj |  |
| `060409` | 394249 | AS-shuttle |  |
| `06040a` | 394250 | bars mask |  |
| `06040b` | 394251 | AS-inside shuttle |  |
| `06040c` | 394252 | shuttle door |  |
| `060410` | 394256 | left |  |
| `060411` | 394257 | TS - left |  |
| `060412` | 394258 | girders |  |
| `060413` | 394259 | girder-ts |  |

### UD shuttle dock 2 (screen 5, `0605`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `060500` | 394496 | door | door to picards double. can enter immediately. |
| `060501` | 394497 | TS-Door 1 |  |
| `060502` | 394498 | door | middle door. cannot enter from screen 5, but can walk through from screen 7. |
| `060503` | 394499 | TS-Door 2 | middle door. cannot open from screen 5, but can walk through from screen 7. |
| `060504` | 394500 | door | door that requires key from screen 7. Foreground door. Not open |
| `060505` | 394501 | TS-door 3 | door that requires key from screen 7. Foreground door. Not open |
| `060506` | 394502 | open door | Foreground door after being opened. |
| `060507` | 394503 | TS-Door 3 | Foreground door after being opened. |
| `060508` | 394504 | shuttle |  |
| `060509` | 394505 | screen startup |  |
| `06050a` | 394506 | All walk to door |  |
| `06050b` | 394507 | door |  |
| `06050c` | 394508 | TS-door 4 |  |
| `06050d` | 394509 | bars mask |  |
| `06050e` | 394510 | friends w Pentara | 0 = Pentara friendly, 1 = Pentara unfriendly. |
| `06050f` | 394511 | shuttle | door mask |
| `060510` | 394512 | niche |  |
| `060511` | 394513 | 1st door mask |  |
| `060512` | 394514 | walk Pentara |  |
| `060513` | 394515 | bump |  |
| `060514` | 394516 | brdnck dor chk-ts |  |
| `060515` | 394517 | Brod mid walk-ts |  |
| `060517` | 394519 | middle door mask |  |
| `060518` | 394520 | middle door startup |  |
| `060519` | 394521 | force field anim |  |

### Testing chamber (screen 6, `0606`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `060600` | 394752 | field generator | before test (no bitmap) |
| `060601` | 394753 | table |  |
| `060602` | 394754 | little gen zap |  |
| `060603` | 394755 | Turn |  |
| `060604` | 394756 | test apparatus |  |
| `060605` | 394757 | Pick Victim |  |
| `060606` | 394758 | smoke1 |  |
| `060607` | 394759 | smoke2 |  |
| `060608` | 394760 | smoke3 |  |
| `060609` | 394761 | left chip on table | index 1 shows the sprite? |
| `06060a` | 394762 | right chip on table |  |
| `06060b` | 394763 | tower chip |  |
| `06060c` | 394764 | Taunt | USE = Picard's taunts Get = Pentara's taunts Look = Brodnack's Taunts |
| `06060e` | 394766 | scr startup timer 2 | Used after successful completion of regenerator zoom screen (screen C) |
| `060610` | 394768 | hurt picard | 1 = Picard alive. |
| `060611` | 394769 | hurt brodnack |  |
| `060612` | 394770 | hurt pentara | When state is 3, pentara is killed |
| `060619` | 394777 | end of game | called when picard is killed. |
| `06061a` | 394778 | screen startup |  |
| `06061b` | 394779 | brodnack's timer |  |
| `06061d` | 394781 | brodnack deal |  |
| `060621` | 394785 | Brodnack's body |  |
| `060622` | 394786 | Pentara's body |  |
| `060623` | 394787 | Pentara's Deal | 0 = deal not made. 1 = deal made. 2 = deal just broken. 3 = deal broken. 4 = no deal and unfriendly. |
| `060624` | 394788 | disk half |  |
| `060625` | 394789 | disk half |  |
| `060626` | 394790 | disk half |  |
| `060627` | 394791 | disk half |  |
| `060628` | 394792 | disk | state 0 means blocks have never been put together. 1 means they have. |
| `060629` | 394793 | disk |  |
| `06062a` | 394794 | disk |  |
| `06062e` | 394798 | test start timer |  |
| `06062f` | 394799 | path |  |
| `060630` | 394800 | path-TS |  |
| `060632` | 394802 | right |  |
| `060633` | 394803 | right-TS |  |
| `060636` | 394806 | field generator | after test (bitmap) |
| `060639` | 394809 | forcefield bm 1 |  |
| `06063a` | 394810 | test over | 0 = still on. 1 = over. |
| `06063c` | 394812 | forcefield bm 2 |  |
| `06063d` | 394813 | forcefield bm 3 |  |
| `060641` | 394817 | do kill brodnack | Does the death throes of Brodnack. |
| `060642` | 394818 | Zap/field -AS | Front |
| `060643` | 394819 | Zap/field -AS | Right |
| `060644` | 394820 | Zap/field -AS | Right |
| `060645` | 394821 | Zap/field -AS | Left |
| `060646` | 394822 | Pentwalktogen-ts |  |
| `060647` | 394823 | disk half | Screen version Brodnack 1. |
| `060648` | 394824 | disk half | Screen version Brodnack 2 |
| `060649` | 394825 | disk half | Screen version Pentara 1 |
| `06064a` | 394826 | disk half | Screen version Pentara 2 |

### Pad and key (screen 7, `0607`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `060700` | 395008 | left |  |
| `060701` | 395009 | TS-left |  |
| `060702` | 395010 | doorway |  |
| `060703` | 395011 | TS-Doorway |  |
| `060704` | 395012 | pedestal |  |
| `060705` | 395013 | TS-Pedestal,Key |  |
| `060706` | 395014 | symbol | 0: player did not look at the doors on screen 5 1: second door only 2: 3rd door |
| `060707` | 395015 | Captain Picard | Voice of double. |
| `060708` | 395016 | Begging Pentara |  |
| `060709` | 395017 | screen start up | If 0 Brodnack or Pentara will Say something, else not. Set to 1 by getting symbol (60706). |
| `06070b` | 395019 | AS-pleading |  |
| `06070c` | 395020 | pedestal |  |
| `06070d` | 395021 | mask, bars |  |
| `060712` | 395026 | symbol | 2nd door looked at only |
| `060713` | 395027 | symbol | 3rd door looked at |
| `060720` | 395040 | force field anim |  |
| `060721` | 395041 | Picard's crossingts |  |
| `060722` | 395042 | Picard Ball 1 |  |
| `060723` | 395043 | Picard Ball 2 |  |
| `060725` | 395045 | Pent's crossing ts |  |
| `060726` | 395046 | Pentara Ball 1 |  |
| `060727` | 395047 | Pentara Ball 2 |  |
| `060728` | 395048 | Brod's crossing ts |  |
| `060729` | 395049 | Brodnack Ball 1 |  |
| `06072a` | 395050 | Brodnack Ball 2 |  |

### Kabilan (screen 8, `0608`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `060800` | 395264 | left |  |
| `060801` | 395265 | TS-To left |  |
| `060802` | 395266 | right |  |
| `060803` | 395267 | TS-To right |  |
| `060804` | 395268 | stasis chamber | creature before release |
| `060805` | 395269 | stasis chamber |  |
| `060806` | 395270 | panel |  |
| `060807` | 395271 | creature | creature after release |
| `060808` | 395272 | screen startup | if in state 1, pentara is in cell |
| `060809` | 395273 | kabilan talk |  |
| `06080a` | 395274 | Pentara react check |  |
| `06080b` | 395275 | glowing door mask |  |
| `06080c` | 395276 | AS- screen 14 |  |
| `06080d` | 395277 | Follow to right -AS |  |
| `06080e` | 395278 | Follow to Left -AS |  |

### UD control tower (screen 9, `0609`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `060900` | 395520 | left |  |
| `060901` | 395521 | TS-left |  |
| `060902` | 395522 | tower | 190 |
| `060903` | 395523 | TS-Tower |  |
| `060904` | 395524 | AS-follow |  |
| `060906` | 395526 | panel |  |
| `060907` | 395527 | AS-readd P & B |  |
| `060908` | 395528 | balls rising |  |
| `060909` | 395529 | Pentara ready |  |
| `06090a` | 395530 | tunnel |  |
| `06090b` | 395531 | AS-left |  |
| `06090c` | 395532 | startup |  |
| `06090d` | 395533 | Brodnack ready |  |

### control complex (screen 10, `060a`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `060a00` | 395776 | mists |  |
| `060a01` | 395777 | panel |  |
| `060a02` | 395778 | Guardian | Before ancient |
| `060a03` | 395779 | Guardian | Ancient |
| `060a04` | 395780 | screen startup |  |
| `060a05` | 395781 | choice made | state 0: win state 1: lose |
| `060a06` | 395782 | top | 554 |
| `060a07` | 395783 | Guardian |  |
| `060a08` | 395784 | bottom | 555 |
| `060a09` | 395785 | Brodnack/Guardian |  |
| `060a0a` | 395786 | Thanks |  |
| `060a0b` | 395787 | Bad ending ts |  |
| `060a0c` | 395788 | Picard assimilation |  |
| `060a0d` | 395789 | brodnack postion-ts |  |
| `060a0e` | 395790 | Pentara position-ts |  |

### Picard's double (screen 11, `060b`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `060b00` | 396032 | Captain Picard |  |
| `060b01` | 396033 | timer obj |  |
| `060b02` | 396034 | artifact |  |
| `060b04` | 396036 | Captain Picard |  |

### Field generator (screen 12, `060c`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `060c00` | 396288 | field coil |  |
| `060c01` | 396289 | air gap | upper gap |
| `060c02` | 396290 | air gap | upper air gap with blocks in place |
| `060c03` | 396291 | air gap | lower gap |
| `060c04` | 396292 | field generator |  |
| `060c05` | 396293 | field emitter |  |
| `060c06` | 396294 | common terminal |  |
| `060c07` | 396295 | disk | 1st two disks set in place |
| `060c09` | 396297 | disks | 3rd set in place |
| `060c0c` | 396300 | energy current |  |
| `060c0d` | 396301 | force field |  |
| `060c0e` | 396302 | timer |  |
| `060c0f` | 396303 | off |  |
| `060c10` | 396304 | field generator |  |
| `060c15` | 396309 | air gap | lower gap with blocks in place |
| `060c16` | 396310 | Timer for 6 |  |
| `060c17` | 396311 | Revelation |  |

### Test apparatus (screen 13, `060d`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `060d00` | 396544 | table | before known = 0. After = 1 |
| `060d01` | 396545 | table | after known |
| `060d02` | 396546 | disk half | before left |
| `060d03` | 396547 | disk half | right |
| `060d04` | 396548 | receptacle | before |
| `060d05` | 396549 | receptacle | left |
| `060d06` | 396550 | receptacle | right |
| `060d07` | 396551 | button |  |
| `060d08` | 396552 | table |  |
| `060d09` | 396553 | w6s6grin |  |
| `060d0a` | 396554 | God of the Disks | State keeps track of how many full blocks have been made (0-3) Use makes full blocks, Get splits blocks and look gets the correct half blocks. |
| `060d0b` | 396555 | disk half | Screen version LEFT (Brodnack) |
| `060d0c` | 396556 | disk half | screen version right (Pentara) |
| `060d10` | 396560 | button |  |

### Final door (screen 14, `060e`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `060e00` | 396800 | door | this is just the bitmap for the door. the description and clickable door is the other door object. the USE result here is a screen start up use, so don't make this object clickable! |
| `060e01` | 396801 | panel | state 2 means pentara is trapped, state 0 means kabilan is trapped |
| `060e02` | 396802 | creature | creature after release |
| `060e03` | 396803 | stasis chamber | creature before release 581 |
| `060e04` | 396804 | Pentara's thanks-ts |  |
| `060e05` | 396805 | Pentara react check |  |
| `060e06` | 396806 | door |  |
| `060e07` | 396807 | tS-pentara trap | traps pentara in confinement cell 0 = not trapped. 1 = trapped. |
| `060e08` | 396808 | bar mask |  |
| `060e09` | 396809 | right |  |
| `060e0a` | 396810 | TS-right |  |
| `060e0b` | 396811 | TS-door |  |
| `060e0c` | 396812 | TS-panel |  |
| `060e0d` | 396813 | tunnel mask |  |
| `060e0e` | 396814 | Stop her -TS |  |
| `060e0f` | 396815 | Captain Pentara |  |
| `060e10` | 396816 | cell timer |  |
| `060e11` | 396817 | AS-walk to door |  |
| `060e12` | 396818 | AS-right |  |
| `060e13` | 396819 | left |  |
| `060e14` | 396820 | TS-left |  |
| `060e15` | 396821 | Walk to tower -AS |  |
| `060e16` | 396822 | Post Picard |  |
| `060e17` | 396823 | Post Brodnack |  |
| `060e18` | 396824 | stasis chamber |  |
| `060e19` | 396825 | Pentara is present |  |
| `060e1a` | 396826 | door mask |  |
| `060e1b` | 396827 | AS-Walk back |  |
| `060e1c` | 396828 | panel anim |  |
| `060e1d` | 396829 | walk pentara |  |

### Panel (screen 15, `060f`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `060f00` | 397056 | screen startup |  |
| `060f01` | 397057 | panel | power bar |
| `060f02` | 397058 | side light |  |
| `060f03` | 397059 | side light |  |
| `060f04` | 397060 | done |  |
| `060f05` | 397061 | Borg |  |
| `060f06` | 397062 | Eliminate Borg Race |  |
| `060f07` | 397063 | Destroy Borg Fleet |  |
| `060f08` | 397064 | panel | Exit |
| `060f09` | 397065 | panel | Exit |
| `060f0a` | 397066 | panel | Exit |

### The Great Outdoors (screen 16, `0610`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `061000` | 397312 | Big Sun |  |
| `061001` | 397313 | Small Sun |  |
| `061002` | 397314 | Lites |  |
| `061003` | 397315 | Startup & End |  |

<a id="world-7"></a>

## World 7 (`07`): Horst III

### Entrance to Site (screen 1, `0701`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `070100` | 459008 | Setup World |  |
| `070101` | 459009 | TS to Second Scr. |  |
| `070102` | 459010 | passageway |  |
| `070103` | 459011 | rubble |  |
| `070104` | 459012 | Stars In Sky |  |
| `070105` | 459013 | Stars In Sky[2] |  |
| `070106` | 459014 | Mask |  |
| `070107` | 459015 | Rock Pile endstate |  |
| `070108` | 459016 | chasm |  |
| `070109` | 459017 | spires |  |
| `07010a` | 459018 | platform |  |
| `07010b` | 459019 | Timer for Advice 2 |  |
| `07010c` | 459020 | rubble |  |

### Site Middle (screen 2, `0702`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `070200` | 459264 | Setup Screen 2 |  |
| `070201` | 459265 | access shaft |  |
| `070202` | 459266 | TS - Leave Site |  |
| `070203` | 459267 | rear of site |  |
| `070204` | 459268 | TS- Investigate |  |
| `070205` | 459269 | stars |  |
| `070206` | 459270 | Stars[2] |  |
| `070207` | 459271 | Mask 7s2mskl |  |
| `070208` | 459272 | W7s2mskc 736 |  |
| `070209` | 459273 | W7s2mskr 737 |  |
| `07020a` | 459274 | stars [3] |  |
| `07020b` | 459275 | skylight |  |
| `07020c` | 459276 | screen |  |
| `07020d` | 459277 | TS- To Screen |  |
| `07020e` | 459278 | generator |  |
| `07020f` | 459279 | Shooting Star Conv |  |

### Site Left (screen 3, `0703`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `070300` | 459520 | Screen Startup | State Variable used 0 initial - 1 if looked or tricordered the scientic instrument or mounting. |
| `070301` | 459521 | main area |  |
| `070302` | 459522 | TS-Main Area |  |
| `070303` | 459523 | stars |  |
| `070304` | 459524 | Stars[2] |  |
| `070305` | 459525 | Stars[3] |  |
| `070306` | 459526 | glow |  |
| `070307` | 459527 | instrument |  |
| `070308` | 459528 | Mask W7s3 - 738 |  |
| `070309` | 459529 | Sprite Mask 739 |  |
| `07030a` | 459530 | Mask 740 |  |
| `07030b` | 459531 | Outpost Trig Riker |  |
| `07030c` | 459532 | gather conv trig |  |
| `07030d` | 459533 | pit |  |
| `07030e` | 459534 | instrument mounting |  |
| `07030f` | 459535 | timer advice off |  |

### Panel (screen 4, `0704`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `070400` | 459776 | Screen Startup |  |
| `070401` | 459777 | screen blank |  |
| `070402` | 459778 | aperture |  |
| `070403` | 459779 | screen |  |
| `070404` | 459780 | exit |  |
| `070405` | 459781 | exit |  |
| `070406` | 459782 | isolinear rod | activated by aperture with isolinear rod |

### Advice Screen (screen 5, `0705`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `070500` | 460032 | Global Advisor |  |
| `070501` | 460033 | Advice Flag 1 |  |
| `070502` | 460034 | Advice Flag 2 S:1 |  |
| `070503` | 460035 | Advice 3 S:2 | left not active so that will move on at entrance to next screen |
| `070504` | 460036 | Advice 4 s4 |  |
| `070505` | 460037 | Advice5 |  |
| `070506` | 460038 | Advice 6 |  |
| `070507` | 460039 | Advice 7 |  |
| `070508` | 460040 | Advice 8 |  |

<a id="world-16"></a>

## World 16 (`10`): Space combat: one screen for each battle

### Example Chodak (screen 1, `1001`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `100100` | 1048832 | Enterprise |  |
| `100101` | 1048833 | Chodak | Uggh. Coordinates are problematic. Since world locations cannot be negative, we cannot represent the entire cartesian coordinate space, in fact we can only represent one quadrant. Sorry, but the beast sucks. |
| `100102` | 1048834 | Romulan |  |
| `100103` | 1048835 | Probe |  |
| `100104` | 1048836 | Ferengi |  |
| `100105` | 1048837 | Starbase |  |
| `100106` | 1048838 | Shuttle |  |

### Example Klingon (screen 2, `1002`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `100200` | 1049088 | Enterprise |  |
| `100201` | 1049089 | Klingon |  |

### Example Romulan (screen 3, `1003`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `100300` | 1049344 | Enterpise |  |
| `100301` | 1049345 | Romulan |  |

### Example Probe (screen 4, `1004`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `100400` | 1049600 | Enterprise |  |
| `100401` | 1049601 | Probe |  |

### Example Enterprise (screen 6, `1006`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `100600` | 1050112 | Enterprise |  |

### Example Meleiu (screen 7, `1007`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `100700` | 1050368 | Enterprise |  |
| `100701` | 1050369 | Chodak |  |
| `100702` | 1050370 | Romulan |  |
| `100703` | 1050371 | Klingon |  |
| `100704` | 1050372 | Garidian |  |
| `100705` | 1050373 | Probe |  |

### Default Screen (screen 8, `1008`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `100800` | 1050624 | Enterprise |  |
| `100801` | 1050625 | Chodak |  |
| `100802` | 1050626 | Romulan |  |
| `100803` | 1050627 | Klingon |  |
| `100804` | 1050628 | Garidian |  |
| `100805` | 1050629 | Ferengi |  |
| `100806` | 1050630 |  |  |

### Pentara (screen 16, `1010`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `101000` | 1052672 | Enterprise |  |
| `101001` | 1052673 | Shuttle |  |
| `101002` | 1052674 | Garidian |  |
| `101003` | 1052675 | Enter |  |
| `101004` | 1052676 | Exit |  |
| `101005` | 1052677 | \*Force Bridge |  |

### Rom Rom pre-inv (screen 32, `1020`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `102000` | 1056768 | Enterprise | kr |
| `102001` | 1056769 | Romulan | Romulan warbird in Romulan space -- pre Romulan invasion. kr |
| `102002` | 1056770 | Enter | kr |

### Rom NZ pre-inv (screen 33, `1021`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `102100` | 1057024 | Enterprise |  |
| `102101` | 1057025 | Romulan |  |

### Rom RomS Pre (screen 34, `1022`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `102200` | 1057280 | Enterprise |  |
| `102201` | 1057281 | Romulan | kr view |
| `102202` | 1057282 | Exit |  |
| `102203` | 1057283 | Enter |  |
| `102204` | 1057284 | Romulan |  |
| `102205` | 1057285 | Romulan |  |
| `102206` | 1057286 | Warp |  |

### Rom NZ Pre (screen 35, `1023`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `102300` | 1057536 | Enterprise |  |
| `102301` | 1057537 | Romulan | kr view |
| `102302` | 1057538 | Enter |  |
| `102303` | 1057539 | Exit |  |
| `102304` | 1057540 | Warp |  |

### Rom NZ Post (screen 36, `1024`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `102400` | 1057792 | Enterprise |  |
| `102401` | 1057793 | Romulan | kr view |
| `102402` | 1057794 | Enter |  |
| `102403` | 1057795 | Exit |  |
| `102404` | 1057796 | Warp |  |

### ModRom NZ Post (screen 37, `1025`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `102500` | 1058048 | Enterprise |  |
| `102501` | 1058049 | Romulan | kr view |
| `102502` | 1058050 | Enter |  |
| `102503` | 1058051 | Exit |  |
| `102504` | 1058052 | Warp |  |

### Rom RomS Post (screen 38, `1026`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `102600` | 1058304 | Enterprise |  |
| `102601` | 1058305 | Romulan | kr view |
| `102602` | 1058306 | Enter |  |
| `102603` | 1058307 | Exit |  |
| `102604` | 1058308 | Warp |  |

### Rom FedS Post (screen 39, `1027`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `102700` | 1058560 | Enterprise |  |
| `102701` | 1058561 | Romulan | kr view |
| `102702` | 1058562 | Enter |  |
| `102703` | 1058563 | Exit |  |
| `102704` | 1058564 | Warp |  |

### Tyralak FedS Post (screen 40, `1028`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `102800` | 1058816 | Enterprise |  |
| `102801` | 1058817 | Romulan |  |

### ModRom FedS Post (screen 41, `1029`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `102900` | 1059072 | Enterprise |  |
| `102901` | 1059073 | Romulan | kr view |
| `102902` | 1059074 | Enter |  |
| `102903` | 1059075 | Exit |  |
| `102904` | 1059076 | Warp |  |

### Ferengi Marauder (screen 48, `1030`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `103000` | 1060864 | Enterprise |  |
| `103001` | 1060865 | Ferengi |  |
| `103002` | 1060866 | Enter |  |
| `103003` | 1060867 | Exit |  |
| `103004` | 1060868 | \*First shot |  |
| `103005` | 1060869 | Warp |  |

### Tybok's Marauder (screen 49, `1031`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `103100` | 1061120 | Enterprise |  |
| `103101` | 1061121 | Ferengi |  |

### Aramut's Marauder (screen 50, `1032`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `103200` | 1061376 | Enterprise |  |
| `103201` | 1061377 | Ferengi |  |

### Rom 5th Scroll 2nd (screen 51, `1033`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `103300` | 1061632 | Enterprise |  |
| `103301` | 1061633 | Romulan | kr view |
| `103302` | 1061634 | Enter |  |
| `103303` | 1061635 | Exit |  |
| `103304` | 1061636 | Warp |  |

### Chodak FedS/NZ (screen 52, `1034`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `103400` | 1061888 | Enterprise |  |
| `103401` | 1061889 | Chodak |  |
| `103402` | 1061890 | Enter |  |
| `103403` | 1061891 | Exit |  |
| `103405` | 1061893 | Probe |  |
| `103406` | 1061894 | Probe |  |

### Probe T1 FedS/NZ (screen 53, `1035`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `103500` | 1062144 | Enterprise |  |
| `103501` | 1062145 | Probe |  |
| `103502` | 1062146 | Enter |  |
| `103503` | 1062147 | Exit |  |

### Probe T2 FedS/NZ (screen 54, `1036`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `103600` | 1062400 | Enterprise |  |
| `103601` | 1062401 | Probe |  |
| `103602` | 1062402 | Enter |  |
| `103603` | 1062403 | Exit |  |

### Chodak Nebula (screen 55, `1037`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `103700` | 1062656 | Enterprise |  |
| `103701` | 1062657 | Chodak |  |
| `103702` | 1062658 | Probe |  |
| `103703` | 1062659 | Enter |  |
| `103704` | 1062660 | Exit |  |

### Probe T1 Nebula (screen 56, `1038`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `103800` | 1062912 | Enterprise |  |
| `103801` | 1062913 | Probe |  |
| `103802` | 1062914 | Enter |  |
| `103803` | 1062915 | Exit |  |

### Probe T2 Nebula (screen 57, `1039`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `103900` | 1063168 | Enterprise |  |
| `103901` | 1063169 | Probe |  |
| `103902` | 1063170 | Enter |  |
| `103903` | 1063171 | Exit |  |

### ModRom T1 Nebula (screen 64, `1040`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `104000` | 1064960 | Enterprise |  |
| `104001` | 1064961 | Romulan | kr view |
| `104002` | 1064962 | Enter |  |
| `104003` | 1064963 | Exit |  |
| `104004` | 1064964 | Warp |  |

### ModRom T2 Nebula (screen 65, `1041`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `104100` | 1065216 | Enterprise |  |
| `104101` | 1065217 | Romulan | kr view |
| `104102` | 1065218 | Enter |  |
| `104103` | 1065219 | Exit |  |
| `104104` | 1065220 | Warp |  |

### Garidian UD (screen 66, `1042`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `104200` | 1065472 | Enterprise |  |
| `104201` | 1065473 | Garidian |  |

### Chodak/Pentara UD (screen 67, `1043`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `104300` | 1065728 | Enterprise |  |
| `104301` | 1065729 | Chodak |  |
| `104302` | 1065730 | Garidian |  |
| `104303` | 1065731 | Enter |  |
| `104304` | 1065732 | Exit |  |

### Probe T2 UD (screen 68, `1044`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `104400` | 1065984 | Enterprise |  |
| `104401` | 1065985 | Probe |  |
| `104402` | 1065986 | Enter |  |
| `104403` | 1065987 | Exit |  |

### Klingon (screen 69, `1045`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `104500` | 1066240 | Enterprise |  |
| `104501` | 1066241 | Klingon |  |
| `104502` | 1066242 | Enter |  |
| `104503` | 1066243 | Exit |  |
| `104504` | 1066244 | \*First shot |  |

### Rom Ayers (screen 70, `1046`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `104600` | 1066496 | Enterprise |  |
| `104601` | 1066497 | Romulan | kr view |
| `104602` | 1066498 | Enter |  |
| `104603` | 1066499 | Exit |  |
| `104604` | 1066500 | Warp |  |

### Romulan Invasion 1 (screen 71, `1047`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `104700` | 1066752 | Enterprise |  |
| `104701` | 1066753 | Romulan | kr view |
| `104702` | 1066754 | Enter |  |
| `104703` | 1066755 | Exit |  |
| `104704` | 1066756 | Warp |  |

### Starbase (screen 80, `1050`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `105000` | 1069056 | Enterprise |  |
| `105001` | 1069057 | Starbase |  |

### 3 Warbirds (screen 81, `1051`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `105100` | 1069312 | Enterprise |  |
| `105101` | 1069313 | Romulan |  |
| `105102` | 1069314 | Romulan |  |
| `105103` | 1069315 | Romulan |  |
| `105104` | 1069316 | Enter |  |
| `105105` | 1069317 | Exit |  |
| `105106` | 1069318 | Unlock Check |  |

### Klingon 'Mother' (screen 82, `1052`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `105200` | 1069568 | Enterprise |  |
| `105201` | 1069569 | Mother |  |
| `105202` | 1069570 | Klingon |  |
| `105203` | 1069571 | Enter |  |
| `105204` | 1069572 | Exit |  |

### Admin Warbird (screen 83, `1053`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `105300` | 1069824 | Enterprise |  |
| `105301` | 1069825 | Romulan |  |
| `105302` | 1069826 | Enter |  |
| `105303` | 1069827 | Exit |  |
| `105304` | 1069828 | Warp |  |

<a id="world-95"></a>

## World 95 (`5f`): USS Enterprise

### Universe Objects (screen 1, `5f01`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `5f0100` | 6226176 | Enterprise |  |
| `5f0101` | 6226177 | Admin World |  |
| `5f0102` | 6226178 | Garidian Warbird |  |
| `5f0103` | 6226179 | Starfleet | Used for hailing for big starfleet conversation. |
| `5f0104` | 6226180 | Zoo World |  |
| `5f0105` | 6226181 | Admiral Williams |  |
| `5f0106` | 6226182 | Admiral Reddreck | This represents the current Starfleet authority within this navigational block. He tells the Enterprise to go to the zoo world. |
| `5f0107` | 6226183 | Constable LLiksze |  |
| `5f0108` | 6226184 | Chancellor Daenub |  |
| `5f0109` | 6226185 | UFD World |  |
| `5f010a` | 6226186 | Shonoisho Epsilon 6 |  |
| `5f010b` | 6226187 | Brodnack |  |
| `5f010c` | 6226188 | Chameleon Switch |  |
| `5f010d` | 6226189 | Tybok |  |
| `5f010e` | 6226190 | Aramut |  |
| `5f010f` | 6226191 | Avakar |  |
| `5f0110` | 6226192 | T'Bak |  |
| `5f0111` | 6226193 | Lucana |  |
| `5f0112` | 6226194 | Tyralak |  |
| `5f0113` | 6226195 | Ky'Dra |  |
| `5f0114` | 6226196 | Aramut Trace |  |
| `5f0115` | 6226197 | Commander Chan |  |
| `5f0116` | 6226198 | U.S.S.Ayers |  |
| `5f0117` | 6226199 | Comm relay 543 |  |
| `5f0118` | 6226200 | Rescue Conv. | This is what the player will hail to reach the bridge conv. |
| `5f0119` | 6226201 | Mertens bridge conv | This is what the player will hail to reach the Mertens bridge conv. |
| `5f011a` | 6226202 | -Origin | Reference point for the start of the game. Used by proximity triggers. |
| `5f011b` | 6226203 | Gombara Pulsar |  |
| `5f011c` | 6226204 | Observation Point | Place from which pulsar in observed. |
| `5f011d` | 6226205 | Mertens Station |  |
| `5f011e` | 6226206 | Starfleet | This is used when there is no response. Bitmap is empty view screen |
| `5f011f` | 6226207 | Romulan Commander |  |
| `5f0120` | 6226208 | Pentara |  |
| `5f0121` | 6226209 | Shanok |  |
| `5f0122` | 6226210 | Chodak Captain |  |
| `5f0123` | 6226211 | Klingon Captain |  |
| `5f0124` | 6226212 | Test-Space Combat |  |
| `5f0125` | 6226213 | Starbase |  |
| `5f0126` | 6226214 | Laraq |  |
| `5f0127` | 6226215 | Ferengi Trader |  |
| `5f0128` | 6226216 | Garidian Scout ship |  |
| `5f0129` | 6226217 | Beam crew aboard | Results take care of changes necessary whan Garidians beamed to Enterprise. |
| `5f012a` | 6226218 | Scout enctr done | Does housekeeping after initial encounter. |
| `5f012b` | 6226219 | Do Chodak Invasion |  |
| `5f012c` | 6226220 | Post ChodakInvasion | result 1 sets starfleet recap. result 2 sets starfleet recap if succeeded. Result 3 does bridge conversation wrap-up and cancels starfleet order. |
| `5f012d` | 6226221 | Outpost Delta-0-8 |  |
| `5f012e` | 6226222 | Post Admin Analysis | if 5f0322 (admin success) state = 1, routes player to pulsar (or back to Horst) through advice. If success = 2, routes player straight to UD. |
| `5f012f` | 6226223 | Ruinore sector | Location for proximity trigger. |
| `5f0130` | 6226224 | Post Admin Warbird | After a forced combat at Allanor, triggers the correct statement pending |
| `5f0131` | 6226225 | life pod |  |
| `5f0132` | 6226226 | Commander Chan | Outpost destroyed |
| `5f0133` | 6226227 | Garidian Scout ship | After Warbird gone. |
| `5f0134` | 6226228 | Pulsar proximity |  |

### Combat Objects (screen 2, `5f02`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `5f0200` | 6226432 | dummy obj 1 |  |
| `5f0201` | 6226433 | dummy obj 2 |  |

### Trigger Objects (screen 3, `5f03`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `5f0300` | 6226688 | empty |  |
| `5f0301` | 6226689 | t01 - Turn Off Chan |  |
| `5f0302` | 6226690 | t02 Force Garidians |  |
| `5f0303` | 6226691 | t03 Bootup trigger |  |
| `5f0304` | 6226692 | t04-beam to world 1 | World one is old test world. This trigger should not happen. |
| `5f0305` | 6226693 | t05-? |  |
| `5f0306` | 6226694 | t06- UD beam down | enables beam down to world 6 |
| `5f0307` | 6226695 | t7-generic advice | This trigger will change all of the crew advice to the generic lines. |
| `5f0308` | 6226696 | t8 Generic Starbase |  |
| `5f0309` | 6226697 | t09 Outpost D08 prx |  |
| `5f030a` | 6226698 | t0a standard orbit | Set state to 0 to disable temporarily. |
| `5f030b` | 6226699 | tb - Major kludge | Restores 5f0631 so arrival triggers can fire again. |
| `5f030c` | 6226700 | empty |  |
| `5f030d` | 6226701 | t0D-Frigis rpx |  |
| `5f030e` | 6226702 | t0e Chase Prb r.prx |  |
| `5f030f` | 6226703 | t0f UD prox (2 LY) |  |
| `5f0310` | 6226704 | t10-Initial Log | fires at start of game - @8,4 |
| `5f0311` | 6226705 | t11-? Strflt hail | I can't tell what this one does. Maybe triggers a starfleet hail about helping the Garidians. |
| `5f0312` | 6226706 | t12-empty (inspace) | Instant trigger. |
| `5f0313` | 6226707 | t13-do nothing timr | Triggers "Towing scout ship back to Neutral Zone". Fires twice. |
| `5f0314` | 6226708 | t14-warpawayf/scout | Clean-up/Setup for warping away from the initial Pentara Conv. This is now used. Also sets Evil Pentara true for cowardice. |
| `5f0315` | 6226709 | t15-Garid sct expld | Forced by entering astrogation. Garidian ship exploding/beaming garidians on-board/pentara conv during warp out. |
| `5f0316` | 6226710 | t16-Data advicetimr | Timer to bring up Data advice player does nothing. |
| `5f0317` | 6226711 | t17 Rikr advicetimr | Timer for Riker advice pop-up when you do nothing. |
| `5f0318` | 6226712 | t18 - orders | Fires Riker's what are your orders Captain 15 seconds after activation. |
| `5f0319` | 6226713 | t19-2nd guest promp | When the garidians are beamed aboard, Worf will keep telling Picard the guest wants to speak with him until he does. |
| `5f031a` | 6226714 | t1a- Garid resc prx | 0 before Garidians rescued, 1 = after garidians rescued. |
| `5f031b` | 6226715 | t1b- Garid resqtimr |  |
| `5f031c` | 6226716 | t1c- Garidresqtimr2 | This serves as a reminder. It has a much longer timer. |
| `5f031d` | 6226717 | t1d- Garid pod rprx |  |
| `5f031e` | 6226718 | t1e- Garid Reprimnd |  |
| `5f031f` | 6226719 | empty |  |
| `5f0320` | 6226720 | t20 Admin Arrival |  |
| `5f0321` | 6226721 | t21 Adm Beam prox |  |
| `5f0322` | 6226722 | t22 Admin success |  |
| `5f0323` | 6226723 | t23 Admin Failure | Sets up Chodak exit and injury conversations. |
| `5f0324` | 6226724 | t24- Admin intro | Does initial Admin conversation. |
| `5f0325` | 6226725 | t25 post admin rprx |  |
| `5f0326` | 6226726 | t26 post admin timr |  |
| `5f0327` | 6226727 | t27 Adm Beam r.prox |  |
| `5f0328` | 6226728 | t28 - Pre Chod Inv |  |
| `5f0329` | 6226729 | t29 - Post Chod Inv | disabled |
| `5f032a` | 6226730 | t2a - Post Horst 2 | Triggers the Chodak invasion or the time conversation after Horst III. Invasion occurs if admin not finished. If invasion already occurred then goes straight to starchart analysis. Time conversation will occur if time standard discovered after Admin completed. |
| `5f032b` | 6226731 | empty |  |
| `5f032c` | 6226732 | empty |  |
| `5f032d` | 6226733 | t2d- chodak probe | state 0: triggers conv. 7,16 state 1: triggers conv. 7,17 |
| `5f032e` | 6226734 | empty |  |
| `5f032f` | 6226735 | empty |  |
| `5f0330` | 6226736 | t30 Zoo Hail 1st | Message from Starfleet - Can be ignored. |
| `5f0331` | 6226737 | t31-zoo ignored ? | Docs say this triggers zoo reminder. Only result is to turn itself off, however. |
| `5f0332` | 6226738 | t32- zoo, Red. hail | Probably for when Redreck is ignored the first time. |
| `5f0333` | 6226739 | t33 - zoo prox log | Activates 36, does @3,3, activates 5f0107, plays movie 45 |
| `5f0334` | 6226740 | t34 -zoo arrival | Does @3,4 |
| `5f0335` | 6226741 | t35 - prox no phasr | deact phaser, act beam-down |
| `5f0336` | 6226742 | t36- get phaser bak | activate phaser, deactivate 5f0107, activate 35, disable beam down, activate t39 (beamdown prox.) |
| `5f0337` | 6226743 | t37-Bev mistake ? | Not used anymore? activates trigger 3c |
| `5f0338` | 6226744 | t38-map2? | Sets beam down map to 2. |
| `5f0339` | 6226745 | t39- Zoo view | Sets zoo viewscreen on arrival. |
| `5f033a` | 6226746 | t3a- map4? |  |
| `5f033b` | 6226747 | t3b Morassia Ending |  |
| `5f033c` | 6226748 | t3c - zoo not used? |  |
| `5f033d` | 6226749 | t3d-Red zoo again? | does 3,9, act 35 |
| `5f033e` | 6226750 | t3e-tric 10053 | act t3f |
| `5f033f` | 6226751 | t3f-tric 10054 |  |
| `5f0340` | 6226752 | t40 - Lab prox | Deactivate itself & activate tc0 (Mertens rev. prox.); activate t41-t46 if st=1; if 5f0613=0, activate "unstable" viewscreen, allow beamdown & stop. Else activate "stable" viewscreen. |
| `5f0341` | 6226753 | t41 -Lifsupprt timr | use 40900, activate t42 & t44, stop t41 & t43 |
| `5f0342` | 6226754 | t42 - lifspprt fail | Use 5f0346. |
| `5f0343` | 6226755 | t43 - Lab LS fails | Inspace timer, 30 minutes long. Triggers 7,5 (life support fails), starts t44 and t42, nukes itself and t41. |
| `5f0344` | 6226756 | t44 - Lab LS pt. 2 | Inspace timer, 15 mins long. Use t45. |
| `5f0345` | 6226757 | t45 - Lab core dump | Inspace timer, 120 minutes long. Dumps Lab power core (@7,8) unless probe seen (5f062f) = 1; then exits probe (@7,16). Stop t41, t42, t43, t44, t45, t46. |
| `5f0346` | 6226758 | t46 - core timer | Use 40901, deact t41,t42,t43,t44,t45 & t46. |
| `5f0347` | 6226759 | t47 - Lab cowardice | Instant trigger; uses t45 (inspace lab core dump). Fired in astrogation if player bails on lab. |
| `5f0348` | 6226760 | t48- chameleon | Changes talk of Chameleon switch. |
| `5f0349` | 6226761 | t49- Lab Mystery?? | Seems to force the scout blow up with auto Pentara hail NOTE: MAY BE DEAD TRIGGER. DOES NOT SEEM TO BE FIRED EVER. |
| `5f034a` | 6226762 | t4a-init Mrtns hail | Calls initial Mertens hail and sets crew advice to generic |
| `5f034b` | 6226763 | t4b-1st Daenub hail |  |
| `5f034c` | 6226764 | t4c- Lab Log |  |
| `5f034d` | 6226765 | t4d-Lab arriv rprt |  |
| `5f034e` | 6226766 | t4e - SF hail/2mins | Two-minute timer which triggers a Star Fleet hail. Hail depends on state of 4e: 1 = Mertens hail,2=Good RI wrap,3=bad RI wrap,4=Chodak Invasion, |
| `5f034f` | 6226767 | t4f-empty (inaway) | 900-count timer trigger. |
| `5f0350` | 6226768 | t50- Activate 51 | act t51 |
| `5f0351` | 6226769 | t51 - frigis arr |  |
| `5f0352` | 6226770 | t52-FRIG RPRX |  |
| `5f0353` | 6226771 | t53- fRIG PRX |  |
| `5f0354` | 6226772 | t54 |  |
| `5f0355` | 6226773 | t55 |  |
| `5f0356` | 6226774 | t56-responseto hail | Response to hail of shonoisho epsilon six. Activated by T'bak conversation in @27,11 |
| `5f0357` | 6226775 | t57-Larq think hail | Gives laraq plenty of time to think about inviting player down. Dead time. |
| `5f0358` | 6226776 | t58-5th beam prox | Proximity trigger for the beam down to the 5th scroll world. Different awayteams handled by flag object 5f060a Activated after Laraq decides to trust Picard. |
| `5f0359` | 6226777 | t59-rprox 5th beam | Reverse proximity trigger for beam down to the 5th scroll world. |
| `5f035a` | 6226778 | t5a 5S success set | Success setup for the 5th scroll world. |
| `5f035b` | 6226779 | t5b: 5th sc failure | Failure setup for the 5th scroll world. |
| `5f035c` | 6226780 | t5c |  |
| `5f035d` | 6226781 | t5d 5S fire destroy | Act t59, does cap log about scroll |
| `5f035e` | 6226782 | t5e 5S key destroy | act t59, do cap log about scroll. |
| `5f035f` | 6226783 | t5f 5S recovery | act t59, do cap log about scroll |
| `5f0360` | 6226784 | t60 UFD prox |  |
| `5f0361` | 6226785 | t61-UD scan |  |
| `5f0362` | 6226786 | t62 |  |
| `5f0363` | 6226787 | t63 |  |
| `5f0364` | 6226788 | t64-unused |  |
| `5f0365` | 6226789 | t65- UD Chat prox |  |
| `5f0366` | 6226790 | t66- play UD arr mv |  |
| `5f0367` | 6226791 | t67-UD flyover mooV |  |
| `5f0368` | 6226792 | t68 |  |
| `5f0369` | 6226793 | t69 |  |
| `5f036a` | 6226794 | t6a |  |
| `5f036b` | 6226795 | t6b |  |
| `5f036c` | 6226796 | t6c |  |
| `5f036d` | 6226797 | t6d |  |
| `5f036e` | 6226798 | t6e |  |
| `5f036f` | 6226799 | t6f |  |
| `5f0370` | 6226800 | t70-Laraq help hail | Triggers hail asking for help against Romulan warbird. |
| `5f0371` | 6226801 | t71-mid Laraq hail |  |
| `5f0372` | 6226802 | t72 Frigis II prox |  |
| `5f0373` | 6226803 | t73-Frigis fight | Proximity trigger. Initiates Romulan battle at Frigis. |
| `5f0374` | 6226804 | t74-Laraq hail/F II | Triggers the post-fight hail from Laraq with all the trimmings. Also kills t73 (Frigis fight prox.). |
| `5f0375` | 6226805 | t75 Post Frigis II | Talked to Laraq about Chodak stuff. Activates timer (t28) for Chodak Invasion and timer and rprox pair for data crystal analysis (t7c, t7d). |
| `5f0376` | 6226806 | t76 - Horst III v.2 |  |
| `5f0377` | 6226807 | t77 - Horst | Note this used to be misnamed t76. |
| `5f0378` | 6226808 | t78 - Horst | Note this used to be missnamed t77. |
| `5f0379` | 6226809 | t79 - Post Horst 2 |  |
| `5f037a` | 6226810 | t7a Horst gnrl prx |  |
| `5f037b` | 6226811 | t7b Horst gnrl rprx |  |
| `5f037c` | 6226812 | t7c - Data anl rprx |  |
| `5f037d` | 6226813 | t7d - Data anl timr |  |
| `5f037e` | 6226814 | t7e - time anly tim | Does time analysis after starchart analysis (note this can only be the pre-admin version.) |
| `5f037f` | 6226815 | t7f- strchrt anly | Timer triggers starchart analysis (after Chodak Invasion). |
| `5f0380` | 6226816 | t80 |  |
| `5f0381` | 6226817 | t81 |  |
| `5f0382` | 6226818 | t82 |  |
| `5f0383` | 6226819 | t83 Bad Mertens end | "Bad" result from Mertens mission. |
| `5f0384` | 6226820 | t84 Medium Mertens | "Medium" result from Mertens mission. |
| `5f0385` | 6226821 | t85 Good Mertens | "Good" result from Mertens mission. |
| `5f0386` | 6226822 | t86 |  |
| `5f0387` | 6226823 | empty |  |
| `5f0388` | 6226824 | empty |  |
| `5f0389` | 6226825 | empty |  |
| `5f038a` | 6226826 | empty |  |
| `5f038b` | 6226827 | empty |  |
| `5f038c` | 6226828 | empty |  |
| `5f038d` | 6226829 | empty |  |
| `5f038e` | 6226830 | empty |  |
| `5f038f` | 6226831 | empty |  |
| `5f0390` | 6226832 | t90 Horst II Prox. |  |
| `5f0391` | 6226833 | t91 |  |
| `5f0392` | 6226834 | empty |  |
| `5f0393` | 6226835 | t93 - RI corral prx |  |
| `5f0394` | 6226836 | t94 - RI corralrprx |  |
| `5f0395` | 6226837 | t95-RomInv run rprx | Proves the player really did run. |
| `5f0396` | 6226838 | t96-RomInv run timr | If player bails from autowarp back to Outpost, this timer continues the sequence of events. |
| `5f0397` | 6226839 | t97 - RI late timr |  |
| `5f0398` | 6226840 | t98 |  |
| `5f0399` | 6226841 | t99 |  |
| `5f039a` | 6226842 | t9a |  |
| `5f039b` | 6226843 | t9b- Nigold Aramut | Real aramut proximity |
| `5f039c` | 6226844 | t9c-Post Aramut | Does Riker's post aramut line, leading to Shonoisho autowarp. |
| `5f039d` | 6226845 | t9d- Joward Aramut | proximity for Joward III |
| `5f039e` | 6226846 | t9e |  |
| `5f039f` | 6226847 | t9f Course Post 543 |  |
| `5f03a0` | 6226848 | ta0 Rom Inv begin |  |
| `5f03a1` | 6226849 | ta1 |  |
| `5f03a2` | 6226850 | ta2- Rom inv Redd | triggers a Reddreck hail and turns starfleet back on. |
| `5f03a3` | 6226851 | ta3-not used |  |
| `5f03a4` | 6226852 | ta4 |  |
| `5f03a5` | 6226853 | ta5- activate Chan |  |
| `5f03a6` | 6226854 | ta6 Relay 543 prox |  |
| `5f03a7` | 6226855 | ta7 |  |
| `5f03a8` | 6226856 | ta8 |  |
| `5f03a9` | 6226857 | ta9 |  |
| `5f03aa` | 6226858 | taa |  |
| `5f03ab` | 6226859 | tab |  |
| `5f03ac` | 6226860 | tac-Ayers done | if 5f0132 = 1, does Ayers success. If 5f0132 = 0, does Ayers fail. 5f0132 is set to 1 in space combat, encounter 46, by destroying Warbird. |
| `5f03ad` | 6226861 | tad |  |
| `5f03ae` | 6226862 | tae Kydra conv. |  |
| `5f03af` | 6226863 | taf |  |
| `5f03b0` | 6226864 | tb0 - Pulsar Prox. |  |
| `5f03b1` | 6226865 | tb1 Obs. Pt. prox |  |
| `5f03b2` | 6226866 | tb2 - pulsar prox 2 | Triggers pulsar conversation if player manually takes Enterprise 30 light years from the Gombara pulsar (instead of relying on the autowarp in the Troi advice. |
| `5f03b3` | 6226867 | tb3- too far encntr | If player warps too far into Romulan space when going after pulsar reading, they get a nasty encounter. |
| `5f03b4` | 6226868 | tb4- Exit encounter | Rprx for encounter on way home from pulsar. |
| `5f03b5` | 6226869 | tb5 - Ruinore scan |  |
| `5f03b6` | 6226870 | tb6 - Dat plsr Adv | rprx sets Data advice to generic. |
| `5f03b7` | 6226871 | tb7- Dat plsr Adv |  |
| `5f03b8` | 6226872 | tb8- turn on tb3 |  |
| `5f03b9` | 6226873 | empty |  |
| `5f03ba` | 6226874 | empty |  |
| `5f03bb` | 6226875 | empty |  |
| `5f03bc` | 6226876 | empty |  |
| `5f03bd` | 6226877 | empty |  |
| `5f03be` | 6226878 | tbe Ayers autowarp |  |
| `5f03bf` | 6226879 | tbf not used |  |
| `5f03c0` | 6226880 | tc0 Lab Wd rev prox | Kills timers, wakes t40 (prox.), kills beamdown. |
| `5f03c1` | 6226881 | tc1-empty (inspace) | Instant trigger. |
| `5f03c2` | 6226882 | tc2- Update |  |
| `5f03c3` | 6226883 | tc3- Cartography |  |
| `5f03c4` | 6226884 | tc4 - Holodeck |  |
| `5f03c5` | 6226885 | tc5- Graviton |  |
| `5f03c6` | 6226886 | tc6 - inverters |  |
| `5f03c7` | 6226887 | tc7- bridge crew |  |
| `5f03c8` | 6226888 | empty |  |
| `5f03c9` | 6226889 | empty |  |
| `5f03ca` | 6226890 | empty |  |
| `5f03cb` | 6226891 | empty |  |
| `5f03cc` | 6226892 | empty |  |
| `5f03cd` | 6226893 | empty |  |
| `5f03ce` | 6226894 | empty |  |
| `5f03cf` | 6226895 | tcf - Encounter 3RM |  |
| `5f03d0` | 6226896 | td0 - Encounter 2 |  |
| `5f03d1` | 6226897 | td1 - Encounter 3 |  |
| `5f03d2` | 6226898 | td2 - Encounter 4 |  |
| `5f03d3` | 6226899 | td3 - Encounter 5 |  |
| `5f03d4` | 6226900 | td4 - Encounter 6 |  |
| `5f03d5` | 6226901 | td5 - Encounter 7 |  |
| `5f03d6` | 6226902 | td6 - Encounter 9 |  |
| `5f03d7` | 6226903 | td7 - Encounter 10 |  |
| `5f03d8` | 6226904 | td8 - Encounter 14 |  |
| `5f03d9` | 6226905 | td9 - Encounter 15 |  |
| `5f03da` | 6226906 | tda - Encounter 16 |  |
| `5f03db` | 6226907 | tdb - Encounter 17 |  |
| `5f03dc` | 6226908 | tdc - Encounter 18 |  |
| `5f03dd` | 6226909 | tdd - Encounter 19 |  |
| `5f03de` | 6226910 | tde - Encounter 20 |  |
| `5f03df` | 6226911 | tdf - Encounter 21 |  |
| `5f03e0` | 6226912 | e0- Wrath o Pentara |  |
| `5f03e1` | 6226913 | te1- Bubbles |  |
| `5f03e2` | 6226914 | te2-poker |  |
| `5f03e3` | 6226915 | te3-evals |  |
| `5f03e4` | 6226916 | te4- Poetry |  |
| `5f03e5` | 6226917 | te5-Drama |  |
| `5f03e6` | 6226918 | te6- Mok'bara |  |
| `5f03e7` | 6226919 | te7 - message |  |
| `5f03e8` | 6226920 | te8 - Lwaxana |  |
| `5f03e9` | 6226921 | te9 - message |  |
| `5f03ea` | 6226922 | tea- food |  |
| `5f03eb` | 6226923 | teb |  |
| `5f03ec` | 6226924 | tec |  |
| `5f03ed` | 6226925 | ted |  |
| `5f03ee` | 6226926 | tee |  |
| `5f03ef` | 6226927 | tef |  |
| `5f03f0` | 6226928 | tf0 |  |
| `5f03f1` | 6226929 | tf1 |  |
| `5f03f2` | 6226930 | tf2 |  |
| `5f03f3` | 6226931 | tf3 |  |
| `5f03f4` | 6226932 | tf4 |  |
| `5f03f5` | 6226933 | tf5 |  |
| `5f03f6` | 6226934 | tf6 |  |
| `5f03f7` | 6226935 | tf7 |  |
| `5f03f8` | 6226936 | tf8 |  |
| `5f03f9` | 6226937 | tf9 |  |
| `5f03fa` | 6226938 | tfa |  |
| `5f03fb` | 6226939 | tfb |  |
| `5f03fc` | 6226940 | tfc |  |
| `5f03fd` | 6226941 | tfd |  |
| `5f03fe` | 6226942 | tfe |  |

### Briefing Room (screen 4, `5f04`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `5f0400` | 6226944 | Lucana |  |
| `5f0401` | 6226945 | T'Bak |  |
| `5f0402` | 6226946 | Avakar |  |
| `5f0403` | 6226947 | Garidians | Used only to keep track of the Garidian conversations. State 1 = Picard agrees to help the garidians. State 2 = Picard already talked to T'Bak. State 3 = Completed auto-warp to Horst III. |

### Bridge Advice (screen 5, `5f05`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `5f0500` | 6227200 | Riker |  |
| `5f0501` | 6227201 | Data |  |
| `5f0502` | 6227202 | Troi |  |
| `5f0503` | 6227203 | Dr. Crusher |  |
| `5f0504` | 6227204 | Worf |  |
| `5f0505` | 6227205 | La Forge |  |

### Flag Objects (screen 6, `5f06`)

| Id | Decimal | Name | Designers' note |
|---|---|---|---|
| `5f0600` | 6227456 | Time Standard | State begins at 0. If time standard info is discovered on Horst III, set the state of this object to 1. |
| `5f0601` | 6227457 | Star Chart | Flag object which tells us if star chart was tricordered or not on Horst III. |
| `5f0602` | 6227458 | -Frigis II cmpletd- | 1(TRUE)=crew has visited Frigis a second time. Set by trigger 75 (which is activated on Frigis during a conversation). |
| `5f0603` | 6227459 | Chameleon Flag |  |
| `5f0604` | 6227460 | Lrq admits chamleon |  |
| `5f0605` | 6227461 | -Did Rom. Invasion- | 1=Romulan Invasion completed. |
| `5f0606` | 6227462 | -Did Chdk Invasion- | 1=Chodak Invasion completed. |
| `5f0607` | 6227463 | Evil Pentara | 0 = nice. 1 = nasty. Set to one if Player ever shoots at Pentara's ship. |
| `5f0608` | 6227464 | Garid Lock Enterprs |  |
| `5f0609` | 6227465 | -Talked to Shanok- | 0=Player should visit Shanok. 1=Visited Shanok or Shanok known to be gone. |
| `5f060a` | 6227466 | Frigis II away team | If 0, use Riker away team. If 1, use away team with Picard. |
| `5f060b` | 6227467 | NO fedSP/NZ encntrs | When the state of this object is 1, Enterprise is on way to Admin and thus may not have any combat encounters (unless the player goes all the way into Romulan space or toodles about the nebula). |
| `5f060c` | 6227468 | Pentara destroyed | 0 = not destroyed, 1 = destroyed in initial encounter. |
| `5f060d` | 6227469 | Inva Drednot dstryd | 0 means dreadnought escaped. 1 = dreadnought destroyed. This is a flag for the Chodak invasion. It is set in tactical. |
| `5f060e` | 6227470 | -Game Master- | USE = check state of all GM flag objects (marked by -'s). When it finds a 0, stop and execute appropriate player prodding (Star Fleet hail, advice, auto-warp, whatever) by USEing flag object. |
| `5f060f` | 6227471 | -Opening completed- | 1=Opening encounter settled peacefully. 2=settled by waxing Pentara. |
| `5f0610` | 6227472 | -Quest accepted- | 1=5th scroll quest accepted from T'Bak. |
| `5f0611` | 6227473 | -Mrtens hail rec'd- | 1=Mertens has hailed Enterprise. Hail may or may not have been ignored. |
| `5f0612` | 6227474 | -Mertens intro'd- | 1=Daenub intro conversation re:Mertens has been heard by player. |
| `5f0613` | 6227475 | -Mertens completed- | 1=Mertens station mission completed by saving power core. 2=core jettisoned but life support restored. 3=core jettisoned, life support failed. |
| `5f0614` | 6227476 | -Zoo hail recieved- | 1=Reddreck hail re:Morassia has been recieved but may have been ignored. |
| `5f0615` | 6227477 | -Zoo intro'd- | 1=Reddreck mission briefing re:Morassia recieved and accepted by player. |
| `5f0616` | 6227478 | -Zoo completed- | 1=Morassia misson completed; Aramut chase introduced. |
| `5f0617` | 6227479 | -Aramut completed- | 1=Aramut tracked down and nailed. |
| `5f0618` | 6227480 | -Frigis I intro'd- | 1=Frigis I (first trip to 5th scroll) mission introduced and described to player. |
| `5f0619` | 6227481 | -Frigis I complete- | 1=First trip to 5th scroll completed, scroll saved; 2=scroll destroyed. |
| `5f061a` | 6227482 | -Rom Inva. intro'd- | 1=Romulan Invasion has begun; player hailed by Reddreck and given orders. GET:IF MERTENS HAIL (5F0611)=1 AND MERTENS COMPLETE (5F0613)=0, TRIGGER ENDGAME RE:DERELICTION OF DUTY. |
| `5f061b` | 6227483 | -Frigis II intro'd- | 1=Second trip to 5th scroll introduced (by hail from Laraq re:Romulan attack @12,0,0). |
| `5f061c` | 6227484 | -Horst III intro'd- | 1=Horst III mission introduced to player (auto-warp, etc.) |
| `5f061d` | 6227485 | -Horst III cmpletd- | 1=Horst III mission completed, star chart examined; 2=completed, star chart examined AND instrument examined. GET: IF STATE=2 AND ADMIN COMPLETE (5F0620) STATE=2, TRIGGER PULSAR INTRO |
| `5f061e` | 6227486 | -Chdk inva intro'd- | 1=Chodak invasion has begun (Starfleet hail received, etc.) |
| `5f061f` | 6227487 | -Allanor intro'd- | 1=Admin world mission introduced (auto-warp, etc.) |
| `5f0620` | 6227488 | -Allanor completed- | 1=Allanor mission completed, star chart examined; 2=Allanor completed, star chart not examined. GET:IF STATE=2 AND HORST (5F061D)=1, TRIGGER RETURN TO HORST; IF STATE=2 AND HORST=2, TRIGGER PULSAR INTRO. |
| `5f0621` | 6227489 | -Pulsar intro'd- | 1=Pulsar trip introduced (auto-warp, etc.) |
| `5f0622` | 6227490 | -Pulsar completed- | 1=Pulsar trip completed (analysis, etc.) |
| `5f0623` | 6227491 | -UD introduced- | 1=UD located, UD mission introduced, auto-warp triggered. |
| `5f0624` | 6227492 | Starchart Analyzed | 0 = Analysis not done yet. 1 = Analysis already done. This is for the Horst III starchart. |
| `5f0625` | 6227493 | Chodak Time Analyzd | 0 = Chodak Time not done. 1 = Chodak time conversation done. |
| `5f0626` | 6227494 | Chodak left Allanor | 0 means Chodak are still on Allanor. 1 means the Chodak exit movie has played. (Used by admin failure trigger.) |
| `5f0627` | 6227495 | Admin Warbird killd | 0 - not. 1 - yes. If the forced combat occurs at Allanor, Riker will warn that the Romulan's may still be patrolling the next time you visit. |
| `5f0628` | 6227496 | Garidians onboard | 0 = not onboard. 1 = onboard. |
| `5f0629` | 6227497 | Scout escape type | 0 = in ship, during battle. 1 = self-destruct while Enterprise present. 2 = self-destruct after Enterprise leaves. 3 = beamed aboard Enterprise. |
| `5f062a` | 6227498 | -Shanok rods gone- | st=1: Daenub has mentioned that the rods were in the destroyed section of the station. |
| `5f062b` | 6227499 | -Starfleet rviewer- | USE: Kill all "game review" actions in the Star Fleet conversation (17,3). Then check state to see which overview to reawaken. |
| `5f062c` | 6227500 | Relay Warbrd killed |  |
| `5f062d` | 6227501 | Rom Invade ending | 0 = Good ending, 1 = bad ending. Results turn off invasion related objects, set Starfleet to post invasion and triggers williams hail. |
| `5f062e` | 6227502 | -probe chase warp?- | 0=no autowarp when chasing probe; 1=use autowarps when chasing probe. |
| `5f062f` | 6227503 | Mertens probe seen | set to 1 if player sees probe on Lab world. used by Chodak invasion wrap up. |
| `5f0630` | 6227504 | UD tactical flag | If 0, UD arrival doesn't go into tactical. If 1, it does. |
| `5f0631` | 6227505 | Major kludge | If state = 1, Lab, Zoo, Horst III.2 and Ruinore sector arrival triggers are disabled. |
| `5f0632` | 6227506 | Allanor Warbrd pend | 1 means the player has been told a Warbird is incoming to Allanor. |
