#ifndef TREK_LOADER_H
#define TREK_LOADER_H

struct Object;
struct PhaserData;

Object *loader_load_object_file(const char *filename);
PhaserData *loader_load_phaser_file(int id);
void *loader_load_phaser_map(int mode);

#include "types.h"

/* functions of loader */
class AlterR;
struct AlterRecord;
class BeamR;
struct BeamdownRecord;
class ChoiceR;
struct ChoiceRecord;
class CommR;
class CommandR;
struct CommandRecord;
struct CommunicateRecord;
class Cond;
struct ConditionRecord;
class ConvR;
struct ConversationRecord;
struct ObjectDescription;
class GeneralR;
struct GeneralRecord;
struct ListNode;
class MajorOrd;
struct ObjectRecord;
class PathR;
struct PathRecord;
class PlanetR;
struct PlanetRecord;
class ReactR;
struct ReactionRecord;
struct Result;
class ScreenR;
struct ScreenRecord;
class TriggerR;
struct TriggerRecord;
MajorOrd *loader_alloc_entry(char **cursor);
CommandR *loader_command_record(CommandRecord *record);
int loader_compare_results(Result **first, Result **second);
AlterR *loader_read_alter(AlterRecord *record);
BeamR *loader_read_beamdown(BeamdownRecord *record);
ChoiceR *loader_read_choice(ChoiceRecord *record);
CommR *loader_read_communicate(CommunicateRecord *record);
Cond *loader_read_condition(ConditionRecord *record);
ConvR *loader_read_conversation(ConversationRecord *record);
ObjectDescription *loader_read_descriptions(char *record);
ListNode *loader_read_entry_list(char **cursor);
GeneralR *loader_read_general(GeneralRecord *record);
Object *loader_read_object_header(ObjectRecord *record);
PathR *loader_read_path(PathRecord *record);
PlanetR *loader_read_planet(PlanetRecord *record);
ReactR *loader_read_reaction(ReactionRecord *record);
ScreenR *loader_read_screen(ScreenRecord *record);
TriggerR *loader_read_trigger(TriggerRecord *record);
Result *loader_skip_result_1119(void *record);
Result *loader_skip_result_1121(void *record);
#endif
