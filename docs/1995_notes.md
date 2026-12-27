# Misleading names to fix

Names in `src/` that say something else than the code does. The original program has no symbols, so most of these names are ours and can be
changed freely: a new name does not change the compiled code. Each row was checked against the code. When a name is fixed, delete its row (and
correct `tools/re/labels.txt` and `docs/engine/` if they use the old name).

Wrong comments and documents are corrected at once and are not listed here. Mistakes of the original program itself are in
[engine/original-bugs.md](engine/original-bugs.md).

| Name now | Where | What it really is | Suggested name |
|---|---|---|---|
| `ConvR::response_id` | `results.h`, `loader.cpp`, `result_conversation` | the **situation** whose response changes. 386 of the 585 changes in the game's files fit only when it is read this way | `situation` |
| `ConvR::state_id` | same | the **response** in that situation (the original's own messages call it ACTIONID) | `response` |
| `ConvR::action_id` | same | the new **state** of the response (`RESPONSE_SET` ... `RESPONSE_LOCKED`) | `new_state` |
| `GENERAL_END_GAME` | `results.h`, `result_general` | makes the next departure at warp play a warp movie that was not shown yet. It does not end the game | `GENERAL_UNLOCK_WARP_MOVIE` |
| `g_ending_requested` | `astro.cpp`, `result.cpp` | the flag that `GENERAL_END_GAME` sets, and nothing else | `g_new_warp_movie_wanted` |
| `Desc::context`, `condition`, `detail` | `results.h`, `loader.cpp` | the **voice** of a description: line, group and subgroup. `object.cpp` reads the same bytes as `ObjectDescription::speech` | use `SpeechRef speech` in both |
| `Desc::text` | same | its first 15 bytes are the numbers of the **crew members** who say the line; the text starts at +0x0f. `object.cpp` has it right as `speakers` and `text` | one shared structure, `ObjectDescription` |
| `g_away_cursor_mode` | `awaycurs.cpp` | the topic of the crew's **hints**, -1 for none. It has nothing to do with the cursor | `g_hint_section` |
| `ALTER_STUN`, `Object::alter_stun` | `results.h`, `result.cpp` | for the crew: **puts a member back** into the away team. Only for other objects does it set the stunned flag | `ALTER_REJOIN_OR_STUN` |
| `ALTER_UNSTUN`, `Object::alter_unstun` | same | for the crew: **takes a member out** of the away team and remembers that he belongs to it | `ALTER_LEAVE_OR_UNSTUN` |
| `Cond::target` | `results.h`, `result.cpp` | the **second** object of "use X on Y", which the rest of the code calls `other` | `other` |
| `converse_load_situation`, `converse_free_situation` | `converse.cpp` | load and free the **whole conversation**, all its situations | `converse_load`, `converse_free` |
| `converse_open_situation` | same | **holds** the conversation from a situation until it ends (or only loads its states when `run` is 0) | `converse_hold` |
