// Dynamic Simple Knock System SKSE - the rule and the two door hooks.
//
// THE RULE (Classify). A locked door, standing in an exterior cell, that teleports to an interior, is somebody's home when the
// door, its other half or the destination cell has an owner, or a living resident is placed in that cell. Left alone: the
// player sneaking or in combat, the player holding the key, the player's own home, the [Exclusions] list, a destination
// location with a dungeon keyword, anybody there hostile to the player. Interior-to-interior doors are left alone on purpose:
// the census shows they are mostly jarls' quarters, temple sanctums and vaults, and nobody knocks from inside the building.
//
// PUBLIC PLACES (1.3.2, Nexus report 2026-11-12: another mod locked the Bannered Mare at night and Knock ran house rules on
// it). A door into a public place is left to the game: no Knock prompt, no box, the vanilla lock. Public is (a) the
// destination location ITSELF carries LocTypeInn (1.3.4: not a parent - Dark's Whiterun Market puts LocTypeInn on the whole
// hold, and every house in Whiterun read as an inn; every inn location in Skyrim.esm, the DLCs, BSHeartland and Wyrmstooth
// carries the keyword on its own record, census 2026-11-15), or (b) the cell's PublicArea flag AS LOADED FROM THE PLUGINS (a
// snapshot of every interior cell taken at kDataLoaded, before any save or let-in - our own let-in sets the flag in memory)
// unless the location chain carries LocTypeHouse. The house exception is there because PublicArea is also set on real homes
// in Skyrim.esm (Nepos's House, Silus's House, the Treasury House, Honorhall, Haelga's Bunkhouse, the player houses), which
// stay knockable. LocTypeStore is NOT public: shopkeepers live in their shops and lock them at night (Belethor's, Arcadia's
// carry no PublicArea), and knocking on a closed shop is what this mod is for.
//
// WHO ANSWERS (the owner, 2026-11-05 and 2026-11-07). Only somebody in the destination cell right now: a living, enabled actor
// whose current cell is that cell. Nobody there: no voice, no let-in, "No one's home. Come back later." The actors are read from the forms in memory, so while the cell is unloaded
// only persistent actors can be seen, and where they are placed by the game while unloaded is what op=check reports.
//
// THE PROMPT AND THE PRESS. Virtual functions on the door form: GetActivateText for the words, Activate for the press, so the
// game's own activate control and its own routing decide the key on keyboard and controller. No key is read here. The press
// shows a choice: Knock, Pick the lock, Leave. A lock is only ever picked because the player chose it, so a refusal can never
// fall through to the lockpicking path, and another mod's automatic picking (with its crime) cannot follow a second press.
//
// PERK CHOICES (1.2.0). A perk that adds an activate choice to locked doors (Ordinator's Bypass Lock) makes the press show
// the engine's choice box first; its default activation reaches the Activate hook while that box answers for the door, and
// the knock box follows. See ActivateChoiceHooks. The knock plays a vanilla sound at the door ([Sound]); the answer's
// loudness is [Voice] iVoiceVolume (ApplyVoiceVolume).
//
// SIMPLE ACTIVATE. po3's Simple Activate rewrites the HUD text after this hook: with Hide Text on doors it drops the first line
// and colours the name line of a crime door. Its source is public (powerof3/SimpleActivateSKSE). While it is loaded the prompt
// is one line, "Knock: name", which it neither shortens nor colours; otherwise two lines, as the game writes them.
//
// WHO DECIDES (the owner, 2026-11-06: "some kind of dialogue where they have to agree to let me in"). A Knock no longer
// opens the door by itself. The resident with the best relationship to the player answers (adults before children, the
// awake before the asleep) and decides (Judge): a friend or better always lets you in; anybody else when the player's
// Speech reaches iKnockSpeech plus penalties for night, for having been woken, for a bounty in their hold, for being seen
// stealing there, and for each rank of dislike. Refused, the box offers Persuade (Speech against iPersuadeSpeech plus the
// same penalties) and Intimidate (the player's level raised by Speech, against theirs scaled by their confidence through
// the game's fIntimidateConfidenceMult settings), once each per refusal, besides Pick the lock and Leave.
//
// THE VOICE, WITHOUT A PLUGIN (the owner, 06:25: "the no esp option"). The answer is spoken from the door with the native
// ObjectReference.Say(topic, speakAs) through the Papyrus VM: the door speaks, the resident's voice type and conditions
// choose the line. The two topics are vanilla DialogueGeneric topics, found by script in Skyrim.esm (2026-11-06) and set
// in [Voice]: let in 039C2A (Trespass Against NPC: "I'll let you stay. This time.", "If you were anyone else, I'd make
// you leave."), refused 06AEA2 (Time To Go: "You need to leave.", with a line for every voice type). A voice type that
// topic has no line for says nothing; the on-screen message still says what happened.
//
// PERSUADE AND INTIMIDATE LINES (the owner, 2026-11-07: "different voice lines for the intimidate or persuade options").
// Found by script in Skyrim.esm (DIAL/INFO records, voice files counted in Skyrim - Voices_en0.bsa), 2026-11-07. Vanilla has
// no stand-alone generic persuade or intimidate topic: every speech check is a quest topic, and the generic answers they
// share are infos of DialogueGenericSharedInfo 01F319 (no conditions, recorded for the 42 generic voice types of
// Skyrim.esm, children included), reached through DialogueFavorGeneric branch topics guarded by GetIntimidateSuccess /
// GetBribeSuccess. So each outcome here names the infos, and the shared topic is narrowed to the chosen one while it is
// said (Narrow). One is picked in turn per outcome:
//   persuaded       0E0CBA "Okay. Just this once." (not MaleOldGrumpy, MaleYoungEager), 0E0CBB "How can I argue with
//                   that?" (not MaleOldGrumpy), 0E0CBC "Okay, okay. You've talked me into it." (not MaleOldGrumpy,
//                   MaleYoungEager)
//   not persuaded   0E0CC3 "You expect me to believe that?", 0E0CC4 "Nah. I don't think so.", 0E0CC5 "That doesn't change
//                   anything."
//   intimidated     0E0CBD "No need to get rough!", 0E0CBE "Whatever you say!", 0E0CBF "Don't hurt me! You win."
//   not intimidated 0E0CC8 "I don't have to take that from you!"; and 03FF6A "I don't have to take this from the likes of
//                   you." (the one info of DialogueFavorGeneric topic 060C94, no conditions, 42 voice types). The other
//                   two vanilla failure lines (0E0CC6, 0E0CC7) promise a fist fight, which never follows here, so are left out.
// A voice type outside those 42 (a DLC or mod voice), or one a line was not recorded for, gets the let-in or refuse topic.
//
// LETTING IN (BeginLetIn). The door's lock is opened in memory and the destination cell's Public flag set in memory, with no
// change flag on either form, so the game's save carries nothing of it. One let-in at a time, kept in one co-save record so a
// save made inside the house still works when loaded. It ends the next time a load finishes with the player in an exterior
// cell: the door locks again and the cell goes back to what it was. Knock, Persuade and Intimidate all let in this way.
// 1.3.2: the way out opens only the lock the door's plugin gave it, at the plugin's level (a resident's AI lock), never a
// lock another mod or the console added or re-levelled (snapshot of every door reference at kDataLoaded, SnapshotPluginLocks).
// 1.3.2: the door is locked again only if Knock unlocked it AND it is still as Knock left it (unlocked, same lock level); a
// door another mod or the console locked, unlocked or re-levelled meanwhile is left as it is (EndLetIn logs which).
//
// NO REPORT TO THE GUARDS (the owner, 2026-11-07). Being let in is not a crime by any path: the lock is opened for the
// player, so no lockpicking crime; walking through an owned door is no crime; a trespass is the only crime of being in a
// home, and the game does not count it in a Public cell - including when a resident's sleep package locks the doors at
// night, which is what makes a home "closed". As a second guard, InitiateTresPassPackage (the warnings that end in a
// trespass alarm, used by residents and guards alike) is refused on every Character and on the player while the player is
// in the let-in cell (SuppressTrespass), with a log line. What stays a crime stays one: stealing, pickpocketing, assault.
// Nor is the player nagged to get out: the engine plays Time To Go (06AEA2 "You need to leave.", infos conditioned on voice
// type only) by itself even in a Public cell, so for the whole let-in, from the moment the door is unlocked for the player
// until it locks again, every Time To Go / Trespass / Trespass Against NPC topic holds no lines (MuteNags), and a watch on
// spoken lines logs any begun while muted.
#include "PCH.h"

#include "Knock.h"

#include "Settings.h"

#include "utils/Logger.h"
#include "utils/Strings.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <filesystem>
#include <cctype>
#include <chrono>
#include <deque>
#include <optional>
#include <thread>
#include <tuple>
#include <format>
#include <functional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <windows.h>
#undef GetObject   // windows.h maps it to GetObjectW, hiding BSScript::Variable::GetObject

namespace knock
{
	namespace
	{
		constexpr std::uint32_t kCoSaveRecord = 'LETI';
		constexpr std::uint32_t kCoSaveVersion = 2;   // 2 (1.3.2): LetIn gained weUnlocked and lockLevel; 1 is still read
		constexpr RE::FormID kPlayerFaction = 0x000DB1;   // Skyrim.esm, PlayerFaction
		constexpr RE::FormID kManakinRace = 0x10760A;     // Skyrim.esm, ManakinRace: a mannequin is not a resident

		// Chosen from the census: every keyword here marks a place that is fought through, none marks a lived-in door of the 276.
		constexpr std::array kDungeonKeywords = {
			"LocTypeDungeon", "LocTypeAnimalDen", "LocTypeBanditCamp", "LocTypeDraugrCrypt", "LocTypeFalmerHive",
			"LocTypeWarlockLair", "LocTypeVampireLair", "LocTypeForswornCamp", "LocTypeGiantCamp", "LocTypeHagravenNest",
			"LocTypeDragonPriestLair", "LocTypeDwarvenAutomatons", "LocTypeSprigganGrove", "LocTypeNordicRuin", "LocTypeMine"
		};

		// Public places (see PUBLIC PLACES at the top). Read from Skyrim.esm's 48 LocType keywords, 2026-11-12: only the inn is
		// a place open to anyone by its type; temples, castles, guilds, jails and barracks come in through PublicArea.
		constexpr const char* kPublicKeyword = "LocTypeInn";
		constexpr const char* kHouseKeyword = "LocTypeHouse";

		enum class Verdict
		{
			kOff, kNoPlayer, kSneaking, kInCombat, kNotLocked, kPlayerHasKey, kNoTeleport, kNotFromExterior, kNotToInterior,
			kExcluded, kDungeon, kPublic, kPlayersOwn, kNotAHome, kHostile, kHome
		};

		const char* Name(Verdict a_v)
		{
			switch (a_v)
			{
			case Verdict::kOff: return "off";
			case Verdict::kNoPlayer: return "no player";
			case Verdict::kSneaking: return "sneaking";
			case Verdict::kInCombat: return "in combat";
			case Verdict::kNotLocked: return "not locked";
			case Verdict::kPlayerHasKey: return "player has the key";
			case Verdict::kNoTeleport: return "no teleport";
			case Verdict::kNotFromExterior: return "door not in an exterior";
			case Verdict::kNotToInterior: return "destination not an interior";
			case Verdict::kExcluded: return "on the exclusion list";
			case Verdict::kDungeon: return "dungeon keyword";
			case Verdict::kPublic: return "public place";
			case Verdict::kPlayersOwn: return "the player's own";
			case Verdict::kNotAHome: return "no owner, no resident";
			case Verdict::kHostile: return "hostile";
			case Verdict::kHome: return "home";
			}
			return "?";
		}

		struct Home
		{
			RE::TESObjectCELL* cell{ nullptr };
			RE::TESForm* owner{ nullptr };
			RE::TESNPC* ownerNPC{ nullptr };
			RE::TESFaction* ownerFaction{ nullptr };
			std::vector<RE::Actor*> residents;   // who may answer, living and enabled (see FindResidents)
			const char* method{ "none" };       // how they were found
			const char* publicWhy{ nullptr };   // Verdict::kPublic: which test made it public
		};

		enum class Act : std::uint8_t { kKnock, kPersuade, kIntimidate, kPick, kLeave, kPeek };

		// What the decision weighs, read from the game (or set through DevBench, see Overrides).
		struct Inputs
		{
			RE::Actor* speaker{ nullptr };
			int speech{ 0 };            // the player's Speech skill
			int playerLevel{ 1 };
			int theirLevel{ 1 };
			int rank{ 0 };              // relationship rank to the player: 4 lover .. 0 acquaintance .. -4 archnemesis
			int confidence{ 2 };        // their Confidence: 0 cowardly .. 4 foolhardy
			float confidenceMult{ 1.0F };
			bool night{ false };
			bool asleep{ false };
			bool child{ false };
			std::uint32_t bounty{ 0 };  // the player's crime gold with their crime faction
			std::uint32_t stolen{ 0 };  // goods seen stolen from that faction, by value
			RE::FormID crimeFaction{ 0 };
		};

		struct Verdicts
		{
			int penalty{ 0 };
			int knockNeed{ 0 };
			int persuadeNeed{ 0 };
			float yourIntimidation{ 0.0F };
			float theirIntimidation{ 0.0F };
			bool friendly{ false };
			bool knock{ false };
			bool persuade{ false };
			bool intimidate{ false };
		};

		// DevBench op=set: values that replace what the game says, until op=clear or the next game load.
		struct Overrides
		{
			std::optional<int> speech, rank, playerLevel, theirLevel, confidence, bounty, stolen;
			std::optional<bool> night, asleep;
		};

		// The last refusal: Persuade and Intimidate are offered for this door until both are used or iRetryHours pass.
		struct Refusal
		{
			RE::FormID door{ 0 };
			RE::FormID speaker{ 0 };
			float at{ 0.0F };           // game days
			bool triedPersuade{ false };
			bool triedIntimidate{ false };
		};

		struct LetIn
		{
			RE::FormID door{ 0 };
			RE::FormID cell{ 0 };
			bool cellWasPublic{ false };
			bool weUnlocked{ false };      // 1.3.2: Knock itself unlocked the door (EndLetIn locks only such a door)
			std::int8_t lockLevel{ 0 };    // 1.3.2: the lock's level when Knock unlocked it (changed meanwhile: not ours to lock)
		};

		// Co-save record version 1 (1.0.0 .. 1.3.1): read on load, then treated as Knock-unlocked at the level found.
		struct LetInV1
		{
			RE::FormID door{ 0 };
			RE::FormID cell{ 0 };
			bool cellWasPublic{ false };
		};

		// Interior cells whose PublicArea flag is set as the plugins load them (kDataLoaded, before any save or let-in).
		std::unordered_set<RE::FormID> g_publicCells;
		bool g_publicCellsBuilt = false;

		// Door references as the plugins load them (kDataLoaded): the lock level of each that has a lock record, and every
		// door reference seen. UnlockWayOut opens only a lock the plugin gave the door (1.3.2, test 43be step 13).
		std::unordered_map<RE::FormID, std::int8_t> g_pluginLocks;
		std::unordered_set<RE::FormID> g_pluginDoors;
		bool g_pluginLocksBuilt = false;

		// The actor table: built once per game, from the forms in memory.
		std::vector<RE::FormID> g_actors;
		bool g_tableBuilt = false;
		std::uint32_t g_tableActors = 0;
		long long g_tableMs = 0;

		std::unordered_set<RE::FormID> g_excludedIDs;
		std::unordered_set<std::string> g_excludedEditorIDs;
		std::uint32_t g_excludedUnresolved = 0;

		RE::FormID g_promptDoor = 0;    // the door last shown as Knock
		// 1.3.4: what has been logged at info this session, once each (rule 14: no per-frame info lines). The prompt verdict per
		// door and verdict, and the doors whose press Knock took although its prompt hook never named them (InputHooks).
		std::unordered_set<std::uint64_t> g_promptVerdictLogged;
		std::unordered_set<RE::FormID> g_foreignPromptLogged;
		RE::FormID g_choiceDoor = 0;    // the door the choice box is open for
		std::vector<Act> g_buttons;     // what each button of the open box does
		// 1.3.6 (Nexus 181500060: Pick the lock closed the box and the box came back). After Pick the lock, every activation of
		// this door by the player goes to the game untouched for kPassWindow seconds of PLAY time (a pausing menu - the perk's
		// activate-choice box, the lockpicking menu - stops the count), not only during PassToGame's own call: the engine's perk
		// choice box (Ordinator's Bypass Lock) is answered frames later and runs the door's Activate then, and a perk script's
		// Activate or a quick second press arrives later too. Each of those used to open the knock box again.
		RE::FormID g_passDoor = 0;      // activations of this door go to the game untouched while g_passLeft > 0
		float g_passLeft = 0.0F;        // play seconds left in the pass window
		constexpr float kPassWindow = 3.0F;
		RE::FormID g_choiceRunDoor = 0; // the door a perk's activate-choice box is answering for, while it answers (ActivateChoiceHooks)
		bool g_simpleActivate = false;
		RE::BGSSoundDescriptorForm* g_knockSound = nullptr;   // [Sound] sKnockSound, played in iKnockSound "full"
		RE::BSResource::ID g_sharpId{};                       // [Sound] iKnockSound "sharp only": our loose file, see ResolveSharpKnock
		bool g_sharpReady = false;
		std::string g_sharpPath;
		RE::BGSSoundDescriptorForm* g_woodSound = nullptr;   // [Sound] iKnockSound "wood": FSTPlayerWoodBarefootSprintL, Skyrim.esm 0E4CA6
		RE::TESIdleForm* g_doorBangIdle = nullptr;           // IdleMT_DoorBang, Skyrim.esm 0ABEF2

		// [Voice] iVoiceVolume below 100: the next spoken line's sound on the door (or on the one speaking) is turned down
		// once it exists, which is a frame or more after Say is sent. `before` is the sound that was there when Say was sent.
		struct VoiceVolume
		{
			RE::FormID door{ 0 };
			RE::FormID speaker{ 0 };
			std::uint32_t before{ static_cast<std::uint32_t>(-1) };
			std::chrono::steady_clock::time_point until{};
		};
		VoiceVolume g_voiceVolume;
		std::uint32_t g_knockSounds = 0, g_voiceVolumeSet = 0, g_voiceVolumeMissed = 0, g_perkChoiceRuns = 0, g_perkDefaultKnock = 0, g_buttonKnocks = 0;
		LetIn g_letIn;
		Refusal g_refusal;
		Overrides g_over;
		RE::TESTopic* g_letInTopic = nullptr;
		RE::TESTopic* g_refuseTopic = nullptr;
		std::string g_lastDecision = "null";   // JSON of the last Judge that acted

		std::uint32_t g_knocks = 0, g_letIns = 0, g_nobody = 0, g_refused = 0, g_promptsShown = 0;
		std::uint32_t g_persuaded = 0, g_notPersuaded = 0, g_intimidated = 0, g_notIntimidated = 0, g_says = 0, g_sayFailed = 0;
		std::uint32_t g_trespassBlocked = 0, g_trespassBlockedThisLetIn = 0;

		// "GET OUT" NAGS (test 1305, 2026-11-07: let in by day, a resident kept saying "You need to leave."). The engine plays
		// the Time To Go topic (DialogueGeneric 06AEA2, its infos conditioned on voice type only - nothing a let-in can make
		// false) and the trespass topics on its own, with no trespass package and in a Public cell. So for the whole let-in,
		// from the moment the door is unlocked for the player, every topic of subtype Time To Go, Trespass and Trespass Against
		// NPC, from any plugin, holds no lines: there is nothing for the game to say. (Muting only after the load into the
		// house, as first built, let one nag chosen on the way in still play - the owner heard it, test 49a0.) The lists come
		// back when the let-in ends. Knock's own refusal is only spoken when no let-in holds. The let-in line itself comes
		// from a Trespass Against NPC topic, so that one topic is muted 3 seconds later, once its Say has picked the line.
		struct MutedTopic
		{
			RE::TESTopic* topic{ nullptr };
			std::uint32_t count{ 0 };
		};
		std::vector<RE::TESTopic*> g_nagTopics;   // found once at data load
		std::vector<MutedTopic> g_muted;          // non-empty while muted
		std::uint32_t g_nagMutes = 0, g_nagLeaks = 0;
		std::uint32_t g_trespassFlagCleared = 0, g_trespassFlagClearedThisLetIn = 0;
		constexpr RE::FormID kTrespassBlockingTopic = 0x08872A;   // Skyrim.esm DialogueGenericTrespassingBlockingTopic
		std::deque<std::string> g_events;

		// THE SPEECH-CHECK LINES (see the file header). The game's generic speech-check answers are shared infos of
		// DialogueGenericSharedInfo, so each line is a topic and the one info of it to speak.
		enum class Speech : std::uint8_t { kPersuaded, kNotPersuaded, kIntimidated, kNotIntimidated };
		struct SpeechLine
		{
			RE::FormID topic;
			RE::FormID info;
			std::array<RE::FormID, 2> lacks;   // generic voice types with no recording of this line
		};
		constexpr RE::FormID kSharedInfoTopic = 0x01F319;   // DialogueGenericSharedInfo
		constexpr RE::FormID kMaleOldGrumpy = 0x013AD7, kMaleYoungEager = 0x013AD1;
		constexpr std::array<std::array<SpeechLine, 3>, 4> kSpeechLines = { {
			{ { { kSharedInfoTopic, 0x0E0CBA, { kMaleOldGrumpy, kMaleYoungEager } }, { kSharedInfoTopic, 0x0E0CBB, { kMaleOldGrumpy, 0 } }, { kSharedInfoTopic, 0x0E0CBC, { kMaleOldGrumpy, kMaleYoungEager } } } },
			{ { { kSharedInfoTopic, 0x0E0CC3, {} }, { kSharedInfoTopic, 0x0E0CC4, {} }, { kSharedInfoTopic, 0x0E0CC5, {} } } },
			{ { { kSharedInfoTopic, 0x0E0CBD, {} }, { kSharedInfoTopic, 0x0E0CBE, {} }, { kSharedInfoTopic, 0x0E0CBF, {} } } },
			{ { { kSharedInfoTopic, 0x0E0CC8, {} }, { 0x060C94, 0x03FF6A, {} }, { 0, 0, {} } } },
		} };
		// The 42 voice types of Skyrim.esm every line above was recorded for (less each line's `lacks`). Any other voice type,
		// from a DLC or a mod, gets the let-in or refuse topic instead.
		constexpr std::array<RE::FormID, 42> kGenericVoices = {
			0x013AD1, 0x013AD2, 0x013AD3, 0x013AD4, 0x013AD5, 0x013AD6, 0x013AD7, 0x013AD8, 0x013AD9, 0x013ADA, 0x013ADB, 0x013ADC,
			0x013ADD, 0x013ADE, 0x013AE0, 0x013AE1, 0x013AE2, 0x013AE3, 0x013AE4, 0x013AE5, 0x013AE6, 0x013AE7, 0x013AE8, 0x013AE9,
			0x013AEA, 0x013AEB, 0x013AEC, 0x013AED, 0x013AEE, 0x013AEF, 0x013AF0, 0x013AF1, 0x013AF2, 0x013AF3, 0x013BC3, 0x01B55F,
			0x09843B, 0x09844F, 0x0AA8D3, 0x0E5003, 0x0EA266, 0x0EA267
		};
		struct ResolvedLine
		{
			RE::TESTopic* topic{ nullptr };
			RE::TESTopicInfo* info{ nullptr };
			const SpeechLine* line{ nullptr };
		};
		std::array<std::vector<ResolvedLine>, 4> g_speech;

		// While a shared info is being spoken, its topic holds only that info (Say picks from the topic's list); the list
		// is put back a few seconds later, once the game has picked the line, or at the next line or game load.
		struct Narrowed
		{
			RE::TESTopic* topic{ nullptr };
			RE::TESTopicInfo** infos{ nullptr };
			std::uint32_t count{ 0 };
		};
		Narrowed g_narrowed;
		RE::TESTopicInfo* g_oneInfo[1]{ nullptr };
		std::uint32_t g_narrowGen = 0;

		std::string Lower(std::string a_s)
		{
			for (char& c : a_s) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
			return a_s;
		}

		std::string Escape(std::string_view a_in)
		{
			std::string out;
			for (const char c : a_in)
			{
				if (c == '\\') { out += "\\\\"; }
				else if (c == '"') { out += "\\\""; }
				else if (c == '\n') { out += "\\n"; }
				else { out += c; }
			}
			return out;
		}

		void Notify(const char* a_text)
		{
#if RUNTIME_LINE == 17
			RE::SendHUDMessage::ShowHUDMessage(a_text, nullptr, true);
#else
			RE::DebugNotification(a_text);
#endif
		}

		void Event(std::string a_text)
		{
			logger::info("{}", a_text);
			g_events.push_back(std::move(a_text));
			if (g_events.size() > 8) { g_events.pop_front(); }
		}

		void Dirty()
		{
			if (auto* player = RE::PlayerCharacter::GetSingleton()) { player->GetPlayerRuntimeData().playerFlags.shouldUpdateCrosshair = true; }
		}

		RE::FormID PlayerFactionID()
		{
			static RE::FormID id = 0;
			if (!id)
			{
				if (auto* dh = RE::TESDataHandler::GetSingleton()) { id = dh->LookupFormID(kPlayerFaction, "Skyrim.esm"); }
			}
			return id;
		}

		// Every actor in memory. Rebuilt for a knock, so actors of a cell still loaded count.
		void BuildTable()
		{
			if (g_tableBuilt) { return; }
			g_tableBuilt = true;
			g_actors.clear();
			g_tableActors = 0;
			const auto start = std::chrono::steady_clock::now();

			const auto& [map, lock] = RE::TESForm::GetAllForms();
			if (!map)
			{
				logger::warn("the game's form table is not available; nobody can answer");
				return;
			}
			RE::BSReadLockGuard guard{ lock };
			for (auto& [id, form] : *map)
			{
				if (!form || form->GetFormType() != RE::FormType::ActorCharacter) { continue; }
				auto* actor = form->As<RE::Actor>();
				if (!actor || actor->IsPlayerRef()) { continue; }
				g_actors.push_back(id);
			}
			g_tableActors = static_cast<std::uint32_t>(g_actors.size());
			g_tableMs = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
			logger::debug("actor table: {} actors in memory, {} ms", g_tableActors, g_tableMs);
		}

		// Where the game holds this actor now.
		RE::TESObjectCELL* CurrentCell(const RE::Actor* a_actor)
		{
			auto* cell = a_actor->GetParentCell();
			return cell ? cell : a_actor->GetSaveParentCell();
		}

		bool IsMannequin(RE::Actor* a_actor)
		{
			auto* race = a_actor ? a_actor->GetRace() : nullptr;
			return race && race->GetLocalFormID() == kManakinRace;
		}

		RE::FIGHT_REACTION ReactionToPlayer(RE::TESFaction* a_faction)
		{
			if (!a_faction) { return RE::FIGHT_REACTION::kNeutral; }
			const auto playerFaction = PlayerFactionID();
			for (const auto* reaction : a_faction->reactions)
			{
				if (reaction && reaction->form && reaction->form->GetFormID() == playerFaction) { return reaction->fightReaction; }
			}
			return RE::FIGHT_REACTION::kNeutral;
		}

		bool Matches(const RE::TESForm* a_form)
		{
			if (!a_form) { return false; }
			if (g_excludedIDs.contains(a_form->GetFormID())) { return true; }
			if (g_excludedEditorIDs.empty()) { return false; }
			const char* editorID = a_form->GetFormEditorID();
			return editorID && editorID[0] && g_excludedEditorIDs.contains(Lower(editorID));
		}

		bool DungeonKeyword(const RE::BGSLocation* a_location)
		{
			int guard = 0;
			for (auto* location = a_location; location && guard < 16; location = location->parentLoc, ++guard)
			{
				for (const char* keyword : kDungeonKeywords)
				{
					if (location->HasKeywordString(keyword)) { return true; }
				}
			}
			return false;
		}

		bool ExcludedLocation(const RE::BGSLocation* a_location)
		{
			int guard = 0;
			for (auto* location = a_location; location && guard < 16; location = location->parentLoc, ++guard)
			{
				if (Matches(location)) { return true; }
			}
			return false;
		}

		bool LocationKeyword(const RE::BGSLocation* a_location, const char* a_keyword)
		{
			int guard = 0;
			for (auto* location = a_location; location && guard < 16; location = location->parentLoc, ++guard)
			{
				if (location->HasKeywordString(a_keyword)) { return true; }
			}
			return false;
		}

		// PublicArea as the plugins set it. The live flag is not that: a let-in sets it in memory (ApplyLetIn). Without the
		// kDataLoaded snapshot (no data handler then), the let-in cell answers from what BeginLetIn saw before changing it.
		bool StoredPublic(const RE::TESObjectCELL* a_cell)
		{
			if (!a_cell) { return false; }
			const auto id = a_cell->GetFormID();
			if (g_publicCellsBuilt) { return g_publicCells.contains(id); }
			static bool warned = false;
			if (!warned)
			{
				warned = true;
				logger::warn("public places: no snapshot of the plugins' PublicArea flags; reading the live flag (the let-in cell from before the let-in)");
			}
			if (g_letIn.door && g_letIn.cell == id) { return g_letIn.cellWasPublic; }
			return a_cell->cellFlags.any(RE::TESObjectCELL::Flag::kPublicArea);
		}

		// Why the cell is a public place (Verdict::kPublic), or nullptr for a place that may be somebody's home.
		const char* PublicPlace(const RE::TESObjectCELL* a_cell, const RE::BGSLocation* a_location)
		{
			if (a_location && a_location->HasKeywordString(kPublicKeyword)) { return "its location is an inn (LocTypeInn)"; }   // own record only
			if (!StoredPublic(a_cell)) { return nullptr; }
			if (LocationKeyword(a_location, kHouseKeyword)) { return nullptr; }   // PublicArea on a house: still a home
			return "the cell is PublicArea in its plugin";
		}

		bool Eligible(RE::Actor* a_actor) { return a_actor && !a_actor->IsDisabled() && !a_actor->IsDead() && !IsMannequin(a_actor); }

		// The cell the actor was placed in by its plugin: where it lives, wherever the game holds it now.
		RE::TESObjectCELL* EditorCell(RE::Actor* a_actor)
		{
			RE::NiPoint3 pos, rot;
			RE::TESForm* worldOrCell = nullptr;
			if (!a_actor || !a_actor->GetEditorLocation(pos, rot, worldOrCell, nullptr) || !worldOrCell) { return nullptr; }
			return worldOrCell->As<RE::TESObjectCELL>();
		}

		// WHO MAY ANSWER. Only somebody inside the house now (the owner, 2026-11-05 and 2026-11-07: "you dont get a response if
		// no one is home, you just get a message saying that no one's home, come back later"). 1.0.0 widened the search to
		// residents placed there and to the owner or owning faction wherever the game held them, so a resident out in town
		// answered and let the player in (Nexus report, 2026-11-07); that widening is gone. Every actor in memory is in the table,
		// and the search takes, in order, stopping at the first that finds anybody:
		//   1. in the cell now (the actor's current parent cell, else its save cell);
		//   2. lives there (editor cell) and the game holds them in no cell at all, so nothing says they are out.
		// Alive, enabled, not a mannequin; hostility is judged on whoever is found. A resident who is not persistent and
		// whose cell is unloaded is not in memory at all, so cannot be found: that door says nobody is home.
		void FindResidents(Home& a_home)
		{
			BuildTable();
			const auto pass = [&a_home](const char* a_method, auto&& a_match) {
				for (const auto id : g_actors)
				{
					auto* actor = RE::TESForm::LookupByID<RE::Actor>(id);
					if (Eligible(actor) && a_match(actor)) { a_home.residents.push_back(actor); }
				}
				if (!a_home.residents.empty()) { a_home.method = a_method; }
				return !a_home.residents.empty();
			};
			if (pass("in the cell now", [&a_home](RE::Actor* a) { return CurrentCell(a) == a_home.cell; })) { return; }
			pass("lives there, held in no cell", [&a_home](RE::Actor* a) { return !CurrentCell(a) && EditorCell(a) == a_home.cell; });
		}

		bool LivesThere(RE::TESObjectCELL* a_cell)
		{
			for (const auto id : g_actors)
			{
				auto* actor = RE::TESForm::LookupByID<RE::Actor>(id);
				if (Eligible(actor) && EditorCell(actor) == a_cell) { return true; }
			}
			return false;
		}

		Verdict Classify(RE::TESObjectREFR* a_door, Home& a_home)
		{
			if (!settings::enabled) { return Verdict::kOff; }
			auto* player = RE::PlayerCharacter::GetSingleton();
			if (!player || !a_door) { return Verdict::kNoPlayer; }
			if (player->IsSneaking()) { return Verdict::kSneaking; }
			if (player->IsInCombat()) { return Verdict::kInCombat; }

			auto* lock = a_door->GetLock();
			if (!lock || !a_door->IsLocked()) { return Verdict::kNotLocked; }
			if (lock->key && player->GetInventoryCounts()[lock->key] > 0) { return Verdict::kPlayerHasKey; }

			const auto destHandle = a_door->extraList.GetTeleportLinkedDoor();
			const auto destPtr = destHandle.get();
			auto* dest = destPtr.get();
			if (!dest) { return Verdict::kNoTeleport; }
			auto* here = a_door->GetParentCell();
			if (!here || here->IsInteriorCell()) { return Verdict::kNotFromExterior; }
			auto* cell = dest->GetParentCell() ? dest->GetParentCell() : dest->GetSaveParentCell();
			if (!cell || !cell->IsInteriorCell()) { return Verdict::kNotToInterior; }
			a_home.cell = cell;

			auto* location = cell->GetLocation();
			if (Matches(a_door) || Matches(a_door->GetBaseObject()) || Matches(dest) || Matches(cell) || ExcludedLocation(location)) { return Verdict::kExcluded; }
			if (DungeonKeyword(location)) { return Verdict::kDungeon; }
			if (const char* why = PublicPlace(cell, location))
			{
				a_home.publicWhy = why;
				return Verdict::kPublic;
			}

			auto* owner = a_door->extraList.GetOwner();
			if (!owner) { owner = dest->extraList.GetOwner(); }
			if (!owner) { owner = cell->GetOwner(); }
			a_home.owner = owner;
			if (owner)
			{
				a_home.ownerNPC = owner->As<RE::TESNPC>();
				a_home.ownerFaction = owner->As<RE::TESFaction>();
				if (a_home.ownerNPC && a_home.ownerNPC == player->GetActorBase()) { return Verdict::kPlayersOwn; }
				if (a_home.ownerFaction && player->IsInFaction(a_home.ownerFaction)) { return Verdict::kPlayersOwn; }
			}

			FindResidents(a_home);

			// Somebody's home even while they are out (the owner, 2026-11-07: "You should still be able to knock and have the
			// option to lockpick or peek"): an owner, or a living actor placed in that cell. Out, the box still opens; a knock
			// gets the no-one's-home message, and no conversation choice is offered.
			if (!owner && a_home.residents.empty() && !LivesThere(a_home.cell)) { return Verdict::kNotAHome; }

			if (ReactionToPlayer(a_home.ownerFaction) == RE::FIGHT_REACTION::kEnemy) { return Verdict::kHostile; }
			for (auto* actor : a_home.residents)
			{
				if (actor->IsHostileToActor(player)) { return Verdict::kHostile; }
			}
			if (a_home.ownerNPC)
			{
				for (const auto& rank : a_home.ownerNPC->factions)
				{
					if (ReactionToPlayer(rank.faction) == RE::FIGHT_REACTION::kEnemy) { return Verdict::kHostile; }
				}
			}
			return Verdict::kHome;
		}

		bool IsDay()
		{
			auto* calendar = RE::Calendar::GetSingleton();
			if (!calendar) { return true; }
			const float hour = calendar->GetHour();
			const float start = static_cast<float>(settings::dayStartHour);
			const float end = static_cast<float>(settings::dayEndHour);
			return start <= end ? (hour >= start && hour < end) : (hour >= start || hour < end);
		}

		// Relationship rank to the player, as the game holds it: the levels run Lover (0) .. Friend (3), Acquaintance (4) ..
		// Archnemesis (8), so rank = 4 - level (4 lover, 1 friend, 0 acquaintance, -4 archnemesis). No record: 0.
		int RankOf(RE::TESNPC* a_npc)
		{
			auto* player = RE::PlayerCharacter::GetSingleton();
			auto* playerBase = player ? player->GetActorBase() : nullptr;
			if (!a_npc || !playerBase) { return 0; }
			const auto* relationship = RE::BGSRelationship::GetRelationship(a_npc, playerBase);
			if (!relationship) { return 0; }
			return 4 - static_cast<int>(relationship->level.underlying());
		}

		bool IsFriend(RE::TESNPC* a_npc) { return RankOf(a_npc) >= 1; }

		bool IsAsleep(RE::Actor* a_actor)
		{
			if (!a_actor) { return false; }
			if (auto* state = a_actor->AsActorState())
			{
				const auto sleep = state->GetSitSleepState();
				if (sleep == RE::SIT_SLEEP_STATE::kWantToSleep || sleep == RE::SIT_SLEEP_STATE::kWaitingForSleepAnim || sleep == RE::SIT_SLEEP_STATE::kIsSleeping) { return true; }
			}
			const auto* package = a_actor->GetCurrentPackage();
			return package && static_cast<std::uint32_t>(package->packData.packType.get()) == static_cast<std::uint32_t>(RE::PACKAGE_PROCEDURE_TYPE::kSleep);
		}

		// Who answers: the best relationship first, then adults before children, then the awake before the asleep.
		RE::Actor* ChooseSpeaker(const Home& a_home)
		{
			RE::Actor* best = nullptr;
			std::tuple<int, int, int> bestKey{ -100, 0, 0 };
			for (auto* actor : a_home.residents)
			{
				if (!actor) { continue; }
				const std::tuple<int, int, int> key{ RankOf(actor->GetActorBase()), actor->IsChild() ? 0 : 1, IsAsleep(actor) ? 0 : 1 };
				if (!best || key > bestKey)
				{
					best = actor;
					bestKey = key;
				}
			}
			return best;
		}

		float GameSetting(const char* a_name, float a_fallback)
		{
			auto* collection = RE::GameSettingCollection::GetSingleton();
			auto* setting = collection ? collection->GetSetting(a_name) : nullptr;
			if (!setting)
			{
				logger::warn("game setting {} not found; using {}", a_name, a_fallback);
				return a_fallback;
			}
			return setting->GetFloat();
		}

		// The vanilla intimidation idea: the target's confidence scales how hard they are to scare.
		float ConfidenceMult(int a_confidence)
		{
			switch (std::clamp(a_confidence, 0, 4))
			{
			case 0: return GameSetting("fIntimidateConfidenceMultCowardly", 1.0F);
			case 1: return GameSetting("fIntimidateConfidenceMultCautious", 1.0F);
			case 3: return GameSetting("fIntimidateConfidenceMultBrave", 1.0F);
			case 4: return GameSetting("fIntimidateConfidenceMultFoolhardy", 1.0F);
			default: return GameSetting("fIntimidateConfidenceMultAverage", 1.0F);
			}
		}

		Inputs Gather(const Home& a_home)
		{
			Inputs in;
			auto* player = RE::PlayerCharacter::GetSingleton();
			in.speaker = ChooseSpeaker(a_home);
			if (!player || !in.speaker) { return in; }

			auto* playerAV = player->AsActorValueOwner();
			auto* theirAV = in.speaker->AsActorValueOwner();
			in.speech = playerAV ? static_cast<int>(playerAV->GetActorValue(RE::ActorValue::kSpeech)) : 0;
			in.playerLevel = player->GetLevel();
			in.theirLevel = in.speaker->GetLevel();
			in.confidence = theirAV ? static_cast<int>(theirAV->GetActorValue(RE::ActorValue::kConfidence)) : 2;
			in.rank = RankOf(in.speaker->GetActorBase());
			in.night = !IsDay();
			in.asleep = IsAsleep(in.speaker);
			in.child = in.speaker->IsChild();

			if (const auto* faction = in.speaker->GetCrimeFaction())
			{
				in.crimeFaction = faction->GetFormID();
				in.bounty = player->GetCrimeGoldValue(faction);
				const auto& stolen = player->GetCrimeValue().stolenItemValueMap;
				if (const auto it = stolen.find(faction); it != stolen.end()) { in.stolen = static_cast<std::uint32_t>(std::max(0, it->second.witnessed)); }
			}

			if (g_over.speech) { in.speech = *g_over.speech; }
			if (g_over.rank) { in.rank = *g_over.rank; }
			if (g_over.playerLevel) { in.playerLevel = *g_over.playerLevel; }
			if (g_over.theirLevel) { in.theirLevel = *g_over.theirLevel; }
			if (g_over.confidence) { in.confidence = *g_over.confidence; }
			if (g_over.bounty) { in.bounty = static_cast<std::uint32_t>(std::max(0, *g_over.bounty)); }
			if (g_over.stolen) { in.stolen = static_cast<std::uint32_t>(std::max(0, *g_over.stolen)); }
			if (g_over.night) { in.night = *g_over.night; }
			if (g_over.asleep) { in.asleep = *g_over.asleep; }
			in.confidenceMult = ConfidenceMult(in.confidence);
			return in;
		}

		Verdicts Judge(const Inputs& a_in)
		{
			Verdicts v;
			v.penalty = (a_in.night ? settings::nightPenalty : 0) + (a_in.asleep ? settings::asleepPenalty : 0) +
			            (settings::bountyGold > 0 && a_in.bounty >= static_cast<std::uint32_t>(settings::bountyGold) ? settings::bountyPenalty : 0) +
			            (settings::thiefGold > 0 && a_in.stolen >= static_cast<std::uint32_t>(settings::thiefGold) ? settings::thiefPenalty : 0) +
			            std::max(0, -a_in.rank) * settings::dislikePenalty;
			v.knockNeed = settings::knockSpeech + v.penalty;
			v.persuadeNeed = settings::persuadeSpeech + v.penalty;
			v.friendly = a_in.rank >= settings::friendRank;
			v.knock = v.friendly || a_in.speech >= v.knockNeed;
			v.persuade = a_in.speech >= v.persuadeNeed;
			v.yourIntimidation = static_cast<float>(a_in.playerLevel) * (1.0F + static_cast<float>(a_in.speech) / 100.0F);
			v.theirIntimidation = static_cast<float>(a_in.theirLevel) * a_in.confidenceMult;
			v.intimidate = v.yourIntimidation >= v.theirIntimidation + static_cast<float>(settings::intimidateMargin);
			return v;
		}

		std::string DecisionJson(const char* a_what, const Inputs& a_in, const Verdicts& a_v)
		{
			return std::format(
				"{{\"what\":\"{}\",\"speaker\":\"{:08X}\",\"name\":\"{}\",\"inputs\":{{\"speech\":{},\"playerLevel\":{},\"theirLevel\":{},\"rank\":{},\"confidence\":{},\"confidenceMult\":{:.2f},"
				"\"night\":{},\"asleep\":{},\"child\":{},\"bounty\":{},\"stolen\":{},\"crimeFaction\":\"{:08X}\"}},"
				"\"result\":{{\"penalty\":{},\"knockNeed\":{},\"persuadeNeed\":{},\"yourIntimidation\":{:.1f},\"theirIntimidation\":{:.1f},\"friendly\":{},\"knock\":{},\"persuade\":{},\"intimidate\":{}}}}}",
				a_what, a_in.speaker ? a_in.speaker->GetFormID() : 0, a_in.speaker ? Escape(a_in.speaker->GetDisplayFullName()) : "",
				a_in.speech, a_in.playerLevel, a_in.theirLevel, a_in.rank, a_in.confidence, a_in.confidenceMult,
				a_in.night, a_in.asleep, a_in.child, a_in.bounty, a_in.stolen, a_in.crimeFaction,
				a_v.penalty, a_v.knockNeed, a_v.persuadeNeed, a_v.yourIntimidation, a_v.theirIntimidation, a_v.friendly, a_v.knock, a_v.persuade, a_v.intimidate);
		}

		std::string WithName(const char* a_text, RE::Actor* a_actor)
		{
			std::string out = a_text ? a_text : "";
			const char* name = a_actor ? a_actor->GetDisplayFullName() : nullptr;
			const std::string who = name && name[0] ? name : "?";
			for (auto at = out.find("{name}"); at != std::string::npos; at = out.find("{name}", at + who.size())) { out.replace(at, 6, who); }
			return out;
		}

		// Papyrus calls back here when Say has run; the result is None either way, so this only logs.
		class SayDone : public RE::BSScript::IStackCallbackFunctor
		{
		public:
			explicit SayDone(std::string a_what) : what(std::move(a_what)) {}
			void operator()(RE::BSScript::Variable) override { logger::debug("Say ({}) ran", what); }
			void SetObject(const RE::BSTSmartPointer<RE::BSScript::Object>&) override {}

		private:
			std::string what;
		};

		void UnmuteForSay(RE::TESTopic* a_topic);

		// THE SUBTITLE NAMES THE ONE ANSWERING (theanothermoonside, Nexus, 2026-11-24: "the subtitle shows the Door itself as the
		// speaker"). The line is said BY the door (SayAs, so it is heard at the door), and the game names a subtitle after the
		// reference that says it, reading that reference's display name LIVE for as long as the subtitle is on screen (Main
		// Agent's test 7fd7, 2026-11-24: an answer's subtitle stayed in SubtitleManager for minutes, long after its sound, and
		// read "Door:" again the moment the name was taken back). So the door carries the resident's name as its own display
		// name (ExtraTextDisplayData, the same data a renamed reference keeps) for as long as SubtitleManager holds an entry
		// spoken by that door, read each frame; when none is left, the door gets its own name back. Before every save
		// (kSaveGame) the name comes off so no save keeps it, and goes back on at the next frame while the subtitle is still
		// up; at a game load it is dropped. Known edge (Fable Agent, 2026-11-24): the knock prompt and the choice box show the
		// home cell's name and fall back to the DOOR's display name when that cell has no name, so at such a door they read
		// the resident's name while the subtitle is up. No named house does that; not yet tested at a nameless cell.
		struct DoorName
		{
			RE::FormID door{ 0 };
			bool hadName{ false };
			std::string oldName;
			std::string speakerName;
			bool named{ false };
		};
		DoorName g_doorName;
		std::uint32_t g_doorNamed = 0, g_doorNameRestored = 0;
		bool g_doorSubtitleSeen = false;
		std::chrono::steady_clock::time_point g_doorWatchStart{};

		void Unname(RE::TESObjectREFR* a_door, const char* a_why)
		{
			if (!a_door || !g_doorName.named) { return; }
			if (g_doorName.hadName) { a_door->SetDisplayName(RE::BSFixedString(g_doorName.oldName.c_str()), true); }
			else { a_door->extraList.RemoveByType(RE::ExtraDataType::kTextDisplayData); }
			g_doorName.named = false;
			++g_doorNameRestored;
			logger::info("door {:08X} name restored ({}): \"{}\"", g_doorName.door, a_why, a_door->GetDisplayFullName());
		}

		void Name(RE::TESObjectREFR* a_door, const char* a_why)
		{
			if (!a_door || g_doorName.named) { return; }
			a_door->SetDisplayName(RE::BSFixedString(g_doorName.speakerName.c_str()), true);
			g_doorName.named = true;
			++g_doorNamed;
			logger::info("door {:08X} named \"{}\" ({})", g_doorName.door, g_doorName.speakerName, a_why);
		}

		// Takes the name back and stops watching.
		void RestoreDoorName(const char* a_why)
		{
			if (!g_doorName.door) { return; }
			Unname(RE::TESForm::LookupByID<RE::TESObjectREFR>(g_doorName.door), a_why);
			g_doorName = {};
		}

		void NameDoorAs(RE::TESObjectREFR* a_door, RE::Actor* a_speaker)
		{
			const char* name = a_speaker->GetDisplayFullName();
			if (!name || !name[0]) { return; }
			if (g_doorName.door && g_doorName.door != a_door->GetFormID()) { RestoreDoorName("a line at another door"); }
			if (g_doorName.door == a_door->GetFormID())
			{
				if (g_doorName.speakerName == name) { Name(a_door, "the spoken line, again"); return; }
				Unname(a_door, "another speaker");
			}
			else
			{
				const auto* text = a_door->extraList.GetByType<RE::ExtraTextDisplayData>();
				g_doorName.door = a_door->GetFormID();
				g_doorName.hadName = text != nullptr;
				g_doorName.oldName = text && text->displayName.c_str() ? text->displayName.c_str() : "";
			}
			g_doorName.speakerName = name;
			g_doorSubtitleSeen = false;
			g_doorWatchStart = std::chrono::steady_clock::now();
			Name(a_door, "the spoken line, the subtitle's speaker");
		}

		// Whether SubtitleManager holds a subtitle spoken by this reference.
		bool HasSubtitleFrom(RE::FormID a_ref)
		{
			auto* manager = RE::SubtitleManager::GetSingleton();
			if (!manager) { return false; }
			RE::BSSpinLockGuard guard(manager->lock);
			for (auto& entry : manager->subtitles)
			{
				auto ref = entry.speaker.get();
				if (ref && ref->GetFormID() == a_ref) { return true; }
			}
			return false;
		}

		// THE ANSWER'S SUBTITLE GOES WHEN THE LINE IS OVER (Yapcop2, Nexus, 2026-11; test 7fd7: it stayed about three minutes).
		// The game takes a subtitle down when its speaker stops talking, and a door never talks, so the entry only went with
		// some far later clean-up - and came back on screen every time the player walked past the door. Each of the door's
		// entries is timed from the frame it is first seen and removed once the line has had time to be spoken and read. The
		// time comes from the text (the voice's own length is not given back by Say): about twelve letters a second, slower
		// than the voices speak, plus a little.
		struct TimedLine
		{
			std::string text;
			std::chrono::steady_clock::time_point since;
		};
		std::vector<TimedLine> g_doorLines;   // the watched door's lines now in SubtitleManager
		std::uint32_t g_subtitlesEnded = 0;

		std::chrono::milliseconds LineTime(std::size_t a_letters)
		{
			return std::chrono::milliseconds(2500 + std::min<std::size_t>(a_letters, 300) * 85);
		}

		// Takes the shown line off the screen. Removing the entry is not enough: nothing then tells the HUD, and the text stays
		// (seen in game 2026-12-19, 15 s after the entry had gone). This is the message the game's own KillSubtitles sends,
		// without the rest of it, which would also drop the lines of everybody else who is talking.
		void HideShownSubtitle()
		{
			auto* queue = RE::UIMessageQueue::GetSingleton();
			auto* names = RE::InterfaceStrings::GetSingleton();
			auto* data = queue && names ? static_cast<RE::HUDData*>(queue->CreateUIMessageData(names->hudData)) : nullptr;
			if (!data) { return; }
			constexpr std::uint32_t kSubtitleHide = 6;
			static_assert(sizeof(data->type) == sizeof(kSubtitleHide));
			std::memcpy(static_cast<void*>(&data->type), &kSubtitleHide, sizeof(kSubtitleHide));
			queue->AddMessage(names->hudMenu, RE::UI_MESSAGE_TYPE::kUpdate, data);
		}

		void EndSpokenSubtitles(RE::FormID a_door)
		{
			auto* manager = RE::SubtitleManager::GetSingleton();
			if (!manager) { return; }
			const auto now = std::chrono::steady_clock::now();
			std::vector<TimedLine> still;
			bool ended = false;
			RE::BSSpinLockGuard guard(manager->lock);
			for (auto it = manager->subtitles.begin(); it != manager->subtitles.end();)
			{
				auto ref = it->speaker.get();
				if (!ref || ref->GetFormID() != a_door) { ++it; continue; }
				const char* raw = it->subtitle.c_str();
				TimedLine line{ raw ? raw : "", now };
				for (const auto& known : g_doorLines)
				{
					if (known.text == line.text) { line.since = known.since; break; }
				}
				if (now - line.since >= LineTime(line.text.size()))
				{
					++g_subtitlesEnded;
					ended = true;
					logger::info("door {:08X}: subtitle taken down after its line ({} letters)", a_door, line.text.size());
					it = manager->subtitles.erase(it);
					continue;
				}
				still.push_back(std::move(line));
				++it;
			}
			if (ended && still.empty())
			{
				// The line on screen is the door's, or nobody's: hidden. Somebody else's stays; the game goes on handling it.
				auto shown = manager->currentSpeaker.get();
				const bool others = shown && shown->GetFormID() != a_door && !manager->subtitles.empty();
				if (!others)
				{
					HideShownSubtitle();
					manager->currentSpeaker = RE::ObjectRefHandle();
				}
			}
			g_doorLines = std::move(still);
		}

		// Each frame while a door is watched: named while a subtitle from it is up (again after a save took the name off),
		// its own name back once none is left. The first frames after the Say may come before the game adds the subtitle, so
		// the watch only ends on an empty list once the subtitle has been seen, or after 10 s without one.
		void ApplyDoorName()
		{
			if (!g_doorName.door) { return; }
			auto* door = RE::TESForm::LookupByID<RE::TESObjectREFR>(g_doorName.door);
			if (!door) { g_doorName = {}; return; }
			EndSpokenSubtitles(g_doorName.door);
			if (HasSubtitleFrom(g_doorName.door))
			{
				g_doorSubtitleSeen = true;
				Name(door, "its subtitle is still up");
				return;
			}
			if (g_doorSubtitleSeen) { RestoreDoorName("its subtitle has gone"); }
			else if (std::chrono::steady_clock::now() - g_doorWatchStart > std::chrono::seconds(10)) { RestoreDoorName("no subtitle in 10 s"); }
		}

		// Whether the topic has a line whose conditions pass for this speaker (voice type and the rest), as the game will ask.
		// Read from the forms in memory, so it holds for a speaker whose cell is not loaded.
		bool HasLineFor(RE::TESTopic* a_topic, RE::Actor* a_speaker)
		{
			if (!a_topic || !a_speaker || !a_topic->topicInfos) { return false; }
			auto* player = RE::PlayerCharacter::GetSingleton();
			for (std::uint32_t i = 0; i < a_topic->numTopicInfos; ++i)
			{
				auto* info = a_topic->topicInfos[i];
				if (info && info->objConditions.IsTrue(a_speaker, player)) { return true; }
			}
			return false;
		}

		// The native ObjectReference.Say(topic, speakAs, false) on the door: the line is played at the door, spoken as the
		// resident, in their voice. Packing the door binds it a base ObjectReference object, as the VM does for any form it
		// is handed.
		bool SayAs(RE::TESObjectREFR* a_door, RE::TESTopic* a_topic, RE::Actor* a_speaker, const char* a_what)
		{
			if (!a_door || !a_topic || !a_speaker)
			{
				++g_sayFailed;
				logger::warn("Say ({}) skipped: door {}, topic {}, speaker {}", a_what, a_door != nullptr, a_topic != nullptr, a_speaker != nullptr);
				return false;
			}
			const bool loaded = a_speaker->Is3DLoaded();
			UnmuteForSay(a_topic);
			if (!HasLineFor(a_topic, a_speaker))
			{
				++g_sayFailed;
				auto* base = a_speaker->GetActorBase();
				const auto* voice = base ? base->GetVoiceType() : nullptr;
				logger::info("Say ({}) not sent: topic {:08X} has no line for {:08X} (voice type {:08X}); the message only", a_what, a_topic->GetFormID(), a_speaker->GetFormID(), voice ? voice->GetFormID() : 0);
				return false;
			}
			auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
			if (!vm)
			{
				++g_sayFailed;
				logger::warn("Say ({}) skipped: the Papyrus VM is not ready", a_what);
				return false;
			}
			RE::BSScript::Variable self;
			self.Pack(a_door);
			auto object = self.GetObject();
			if (!object)
			{
				++g_sayFailed;
				logger::warn("Say ({}) skipped: door {:08X} has no script object", a_what, a_door->GetFormID());
				return false;
			}
			auto* args = RE::MakeFunctionArguments(static_cast<RE::TESTopic*>(a_topic), static_cast<RE::Actor*>(a_speaker), false);
			RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> callback{ new SayDone(a_what) };
			const bool sent = vm->DispatchMethodCall(object, RE::BSFixedString("Say"), args, callback);
			if (sent) { ++g_says; NameDoorAs(a_door, a_speaker); }
			else { ++g_sayFailed; }
			if (sent && settings::voiceVolume < 100)
			{
				auto* say = a_door->extraList.GetByType<RE::ExtraSayToTopicInfo>();
				g_voiceVolume = { a_door->GetFormID(), a_speaker->GetFormID(), say ? say->sound.soundID : static_cast<std::uint32_t>(-1),
					std::chrono::steady_clock::now() + std::chrono::seconds(5) };
			}
			logger::info("Say ({}): topic {:08X}{} at door {:08X} as {:08X} ({}) {}", a_what, a_topic->GetFormID(),
				a_topic->numTopicInfos == 1 && a_topic->topicInfos[0] ? std::format(" info {:08X}", a_topic->topicInfos[0]->GetFormID()) : std::string(),
				a_door->GetFormID(), a_speaker->GetFormID(), loaded ? "speaker loaded" : "speaker not loaded", sent ? "sent" : "REFUSED by the VM");
			return sent;
		}

		void RestoreNarrowed()
		{
			if (!g_narrowed.topic) { return; }
			g_narrowed.topic->topicInfos = g_narrowed.infos;
			g_narrowed.topic->numTopicInfos = g_narrowed.count;
			g_narrowed = {};
		}

		void Narrow(RE::TESTopic* a_topic, RE::TESTopicInfo* a_info)
		{
			RestoreNarrowed();
			if (a_topic->numTopicInfos == 1 && a_topic->topicInfos && a_topic->topicInfos[0] == a_info) { return; }
			g_narrowed = { a_topic, a_topic->topicInfos, a_topic->numTopicInfos };
			g_oneInfo[0] = a_info;
			a_topic->topicInfos = g_oneInfo;
			a_topic->numTopicInfos = 1;
			const auto gen = ++g_narrowGen;
			std::thread([gen]() {
				std::this_thread::sleep_for(std::chrono::milliseconds(3000));
				if (auto* tasks = SKSE::GetTaskInterface())
				{
					tasks->AddTask([gen]() {
						if (gen == g_narrowGen) { RestoreNarrowed(); }
					});
				}
			}).detach();
		}

		// A persuade or intimidate outcome: one of its lines in the speaker's voice, or the fallback topic when their voice
		// type has none of them.
		bool SaySpeech(RE::TESObjectREFR* a_door, Speech a_speech, RE::Actor* a_speaker, RE::TESTopic* a_fallback, const char* a_what)
		{
			auto* base = a_speaker ? a_speaker->GetActorBase() : nullptr;
			const auto* voice = base ? base->GetVoiceType() : nullptr;
			const RE::FormID vt = voice ? voice->GetFormID() : 0;
			std::vector<const ResolvedLine*> usable;
			if (vt && std::find(kGenericVoices.begin(), kGenericVoices.end(), vt) != kGenericVoices.end())
			{
				for (const auto& line : g_speech[static_cast<std::size_t>(a_speech)])
				{
					if (std::find(line.line->lacks.begin(), line.line->lacks.end(), vt) == line.line->lacks.end()) { usable.push_back(&line); }
				}
			}
			if (usable.empty())
			{
				logger::info("Say ({}): no speech-check line for voice type {:08X}; the {} topic instead", a_what, vt, a_fallback == g_letInTopic ? "let-in" : "refuse");
				return SayAs(a_door, a_fallback, a_speaker, a_what);
			}
			static std::uint32_t turn = static_cast<std::uint32_t>(std::chrono::steady_clock::now().time_since_epoch().count());
			const auto* pick = usable[(turn++) % usable.size()];
			Narrow(pick->topic, pick->info);
			return SayAs(a_door, pick->topic, a_speaker, a_what);
		}

		// TRESPASS (the owner, 2026-11-07: "if you're let in by knocking on the door or persuading, then they don't report
		// you to the guards"). The Public flag on the let-in cell is what keeps the household from treating the player as an
		// intruder. As a second guard, while a let-in holds and the player stands in its cell, nobody may start the trespass
		// package on the player (the warnings that end in a trespass crime): the game's Character::InitiateTresPassPackage is
		// refused here. Knock, Persuade and Intimidate all let in through BeginLetIn, so all three are covered alike.
		bool SuppressTrespass(RE::Actor* a_who)
		{
			if (!g_letIn.cell) { return false; }
			auto* player = RE::PlayerCharacter::GetSingleton();
			auto* cell = player ? player->GetParentCell() : nullptr;
			if (!cell || cell->GetFormID() != g_letIn.cell) { return false; }
			++g_trespassBlocked;
			if (++g_trespassBlockedThisLetIn == 1)
			{
				Event(std::format("trespass suppressed: {:08X} would have started the trespass package in let-in cell {:08X}", a_who ? a_who->GetFormID() : 0, g_letIn.cell));
			}
			else
			{
				logger::debug("trespass suppressed again ({}): {:08X} in cell {:08X}", g_trespassBlockedThisLetIn, a_who ? a_who->GetFormID() : 0, g_letIn.cell);
			}
			return true;
		}

		// THE PLAYER'S TRESPASSING STATE (the owner, 2026-11-07 17:13: let in, Olfrid still said "You're not supposed to be
		// here." on entry and as his only answer when spoken to). That line is DialogueGenericTrespassingBlockingTopic 08872A:
		// one info (088739, shared line 08875B "You're not supposed to be in here."), conditions IsTrespassing on the player
		// == 1 and on the speaker == 0, a blocking topic that takes over the conversation. So the game held the player as
		// trespassing in spite of the Public flag. Its source is the player's own kIsTrespassing flag, which the game sets
		// during the player's update; while a let-in holds and the player stands in its cell, the flag is cleared right after
		// every update, so IsTrespassing reads false for the rest of the frame. (The blocking topic is also muted with the
		// nags.) Ownership is untouched: taking their things is still theft.
		void ClearTrespassing(RE::PlayerCharacter* a_player)
		{
			if (!g_letIn.cell || !a_player) { return; }
			auto& flags = a_player->GetActorRuntimeData().boolFlags;
			if (!flags.all(RE::Actor::BOOL_FLAGS::kIsTrespassing)) { return; }
			auto* cell = a_player->GetParentCell();
			if (!cell || cell->GetFormID() != g_letIn.cell) { return; }
			flags.reset(RE::Actor::BOOL_FLAGS::kIsTrespassing);
			++g_trespassFlagCleared;
			if (++g_trespassFlagClearedThisLetIn == 1)
			{
				Event(std::format("the game marked the player as trespassing in let-in cell {:08X}; cleared (and after every update while the let-in holds)", g_letIn.cell));
			}
		}

		// VOICE VOLUME (the owner, 2026-11-08). ObjectReference.Say returns no sound handle; the game keeps the spoken line's
		// sound in the speaking reference's ExtraSayToTopicInfo (CommonLibSSE-NG: BSSoundHandle sound at 0x28). Each frame
		// after a Say, until a new sound shows up there (on the door, else on the one speaking as) or 5 seconds pass, that
		// handle gets BSSoundHandle::SetVolume(iVoiceVolume / 100). At 100 nothing is touched: the game's own loudness.
		void ApplyVoiceVolume()
		{
			if (!g_voiceVolume.door) { return; }
			for (const RE::FormID id : { g_voiceVolume.door, g_voiceVolume.speaker })
			{
				auto* ref = id ? RE::TESForm::LookupByID<RE::TESObjectREFR>(id) : nullptr;
				auto* say = ref ? ref->extraList.GetByType<RE::ExtraSayToTopicInfo>() : nullptr;
				if (!say || !say->sound.IsValid() || (id == g_voiceVolume.door && say->sound.soundID == g_voiceVolume.before)) { continue; }
				const float volume = static_cast<float>(settings::voiceVolume) / 100.0F;
				const bool set = say->sound.SetVolume(volume);
				if (set) { ++g_voiceVolumeSet; }
				Event(std::format("voice volume {}% on the spoken line's sound {:08X} of {:08X} ({}): {}", settings::voiceVolume, say->sound.soundID, id,
					id == g_voiceVolume.door ? "the door" : "the one speaking", set ? "set" : "REFUSED by the sound"));
				g_voiceVolume = {};
				return;
			}
			if (std::chrono::steady_clock::now() > g_voiceVolume.until)
			{
				++g_voiceVolumeMissed;
				Event(std::format("voice volume {}%: no spoken line's sound appeared on door {:08X} or speaker {:08X} within 5 s; the line played at full loudness",
					settings::voiceVolume, g_voiceVolume.door, g_voiceVolume.speaker));
				g_voiceVolume = {};
			}
		}

		// THE ANSWER WAITS FOR THE KNOCK (Main Agent's order 3, 2026-11-09). A Knock's answer (let in, refused, nobody home) comes
		// when the knock has finished: wood after the last knock (5150 ms) plus a 750 ms beat, sharp only and full at the end of
		// the sound that plays, off at once. Cancelled with the wood knocks, and when the player leaves the door's cell or goes
		// more than 400 units from it. A Knock pressed while an answer is pending is ignored.
		constexpr float kAnswerBeatSeconds = 0.750F;
		struct PendingAnswer
		{
			RE::FormID door{ 0 };
			float wait{ 0.0F };
			float elapsed{ 0.0F };
		};
		std::optional<PendingAnswer> g_answer;
		void TickPendingAnswer(RE::PlayerCharacter* a_player, float a_delta);   // defined after Attempt
		void TickPass(float a_delta);                                            // defined with PassToGame

		// Plays a sound descriptor at the door, following it. `a_what` names it in the log. `a_seconds` gets the sound's length
		// as the audio manager reports it (0 when it reports none).
		bool PlayDescriptorAt(RE::TESObjectREFR* a_door, RE::BGSSoundDescriptorForm* a_sound, const std::string& a_what, float* a_seconds = nullptr)
		{
			auto* audio = RE::BSAudioManager::GetSingleton();
			if (!audio || !a_door || !a_sound) { return false; }
			RE::BSSoundHandle handle;
#if RUNTIME_LINE == 17
			const bool built = audio->GetSoundHandle(handle, a_sound);
#else
			const bool built = audio->BuildSoundDataFromDescriptor(handle, a_sound);
#endif
			if (!built || !handle.IsValid())
			{
				logger::warn("knock sound ({}): the audio manager built no sound", a_what);
				return false;
			}
			handle.SetPosition(a_door->GetPosition());
			if (auto* node = a_door->Get3D()) { handle.SetObjectToFollow(node); }
			const bool played = handle.Play();
			if (played) { ++g_knockSounds; }
			if (a_seconds) { *a_seconds = static_cast<float>(handle.GetDuration()) / 1000.0F; }
			Event(std::format("knock sound ({}) at door {:08X}: {}", a_what, a_door->GetFormID(), played ? "playing" : "NOT played"));
			return played;
		}

		// THE WOOD KNOCK (a Nexus player's idea and timings, kialiva, 2026-11-09). The player plays the vanilla idle
		// IdleMT_DoorBang, and the vanilla wood footstep FSTPlayerWoodBarefootSprintL plays at the door 1450, 1850, 4550, 4850
		// and 5150 ms after the idle starts (DSK has no animation start event of its own, so the clock starts when DSK starts
		// the idle; it runs on the player's update, so it stops with the game in menus). The knocks still to come are cancelled
		// when the idle is interrupted: the player moves away, draws or sheathes, plays another idle, or changes cell. When the
		// idle cannot be started (first person on some setups), the knocks still play on the same clock.
		constexpr std::array<float, 5> kWoodKnockSeconds{ 1.450F, 1.850F, 4.550F, 4.850F, 5.150F };
		struct WoodKnock
		{
			RE::FormID door{ 0 };
			RE::FormID cell{ 0 };
			RE::NiPoint3 start{};
			float elapsed{ 0.0F };
			std::size_t next{ 0 };
			bool idle{ false };
			bool weaponDrawn{ false };
		};
		std::optional<WoodKnock> g_wood;

		void StartWoodKnock(RE::TESObjectREFR* a_door)
		{
			auto* player = RE::PlayerCharacter::GetSingleton();
			if (!player || !a_door || !g_woodSound) { return; }
			WoodKnock w;
			w.door = a_door->GetFormID();
			w.cell = player->GetParentCell() ? player->GetParentCell()->GetFormID() : 0;
			w.start = player->GetPosition();
			w.weaponDrawn = player->AsActorState() && player->AsActorState()->IsWeaponDrawn();
			auto* process = player->GetActorRuntimeData().currentProcess;
			w.idle = g_doorBangIdle && process && process->PlayIdle(player, g_doorBangIdle, a_door);
			g_wood = w;
			Event(std::format("wood knock on {:08X}: idle IdleMT_DoorBang {}; 5 knocks queued", w.door, w.idle ? "started" : "NOT started (knocks play on the same clock)"));
		}

		void TickWoodKnock(RE::PlayerCharacter* a_player, float a_delta)
		{
			if (!g_wood || !a_player) { return; }
			auto& w = *g_wood;
			const char* why = nullptr;
			const auto* cell = a_player->GetParentCell();
			if ((cell ? cell->GetFormID() : 0) != w.cell) { why = "changed cell"; }
			else if (a_player->GetPosition().GetDistance(w.start) > 48.0F) { why = "moved away"; }
			else if (const bool drawn = a_player->AsActorState() && a_player->AsActorState()->IsWeaponDrawn(); drawn != w.weaponDrawn) { why = drawn ? "drew a weapon" : "sheathed"; }
			else if (w.idle)
			{
				auto* process = a_player->GetActorRuntimeData().currentProcess;
				auto* mh = process ? process->middleHigh : nullptr;
				if (mh && mh->lastIdlePlayed && mh->lastIdlePlayed != g_doorBangIdle) { why = "played another idle"; }
			}
			if (why)
			{
				Event(std::format("wood knock on {:08X}: interrupted ({}) after {} of 5 knocks; the rest cancelled{}", w.door, why, w.next,
					g_answer ? ", and the answer with them" : ""));
				g_wood.reset();
				g_answer.reset();
				return;
			}
			w.elapsed += a_delta;
			while (w.next < kWoodKnockSeconds.size() && w.elapsed >= kWoodKnockSeconds[w.next])
			{
				auto* door = RE::TESForm::LookupByID<RE::TESObjectREFR>(w.door);
				PlayDescriptorAt(door, g_woodSound, std::format("wood {} of 5 at {:.0f} ms", w.next + 1, kWoodKnockSeconds[w.next] * 1000.0F));
				++w.next;
			}
			if (w.next >= kWoodKnockSeconds.size()) { g_wood.reset(); }
		}

		struct PlayerHooks
		{
			static void Update(RE::PlayerCharacter* a_this, float a_delta)
			{
				_Update(a_this, a_delta);
				ClearTrespassing(a_this);
				ApplyVoiceVolume();
				ApplyDoorName();
				TickWoodKnock(a_this, a_delta);
				TickPendingAnswer(a_this, a_delta);
				TickPass(a_delta);
			}
			static inline REL::Relocation<decltype(Update)> _Update;
		};

		struct TrespassHooks
		{
			static bool Character(RE::Character* a_this, RE::TrespassPackage* a_package)
			{
				return SuppressTrespass(a_this) ? false : _Character(a_this, a_package);
			}
			static bool Player(RE::PlayerCharacter* a_this, RE::TrespassPackage* a_package)
			{
				return SuppressTrespass(a_this) ? false : _Player(a_this, a_package);
			}
			static inline REL::Relocation<decltype(Character)> _Character;
			static inline REL::Relocation<decltype(Player)> _Player;
		};

		// a_fresh: a new let-in (BeginLetIn) records whether Knock unlocks the door and at what level; a let-in read back from
		// the co-save keeps what was recorded then and unlocks again only a door Knock had unlocked.
		void ApplyLetIn(bool a_fresh)
		{
			auto* door = RE::TESForm::LookupByID<RE::TESObjectREFR>(g_letIn.door);
			auto* cell = RE::TESForm::LookupByID<RE::TESObjectCELL>(g_letIn.cell);
			auto* lock = door ? door->GetLock() : nullptr;
			if (!door) { logger::warn("let-in: door {:08X} not found; nothing unlocked", g_letIn.door); }
			else if (!lock) { logger::warn("let-in: door {:08X} has no lock; nothing unlocked", g_letIn.door); }
			if (lock)
			{
				if (a_fresh)
				{
					g_letIn.weUnlocked = door->IsLocked();
					g_letIn.lockLevel = lock->baseLevel;
				}
				if (g_letIn.weUnlocked) { lock->SetLocked(false); }
				logger::debug("let-in: door {:08X} {} (lock level {}, Knock unlocked it: {})", g_letIn.door, g_letIn.weUnlocked ? "unlocked" : "left as it is",
					static_cast<int>(g_letIn.lockLevel), g_letIn.weUnlocked);
			}
			if (cell) { cell->cellFlags.set(RE::TESObjectCELL::Flag::kPublicArea); }
			else { logger::warn("let-in: cell {:08X} not found; not made public", g_letIn.cell); }
		}

		// LEAVING FROM INSIDE (Nexus report, 2026-11-07: let in while the owner was out, the player had to pick the lock to get
		// out). This mod never locks the inside door: EndLetIn locks only the outside door, and only once a load has finished
		// with the player outside. The inside door is locked by the game itself - a resident's AI package locks the doors of
		// their home as they leave or turn in - and 161 vanilla homes carry a lock record on the inside door. So while a let-in
		// holds, any locked door of the let-in house that leads outside is unlocked in memory when the player looks at it or
		// presses it: whoever let you in, you can always walk out.
		bool UnlockWayOut(RE::TESObjectREFR* a_door)
		{
			if (!g_letIn.door || !a_door || !a_door->IsLocked()) { return false; }
			auto* here = a_door->GetParentCell();
			if (!here || here->GetFormID() != g_letIn.cell) { return false; }
			const auto destPtr = a_door->extraList.GetTeleportLinkedDoor().get();
			auto* dest = destPtr.get();
			auto* outside = dest ? (dest->GetParentCell() ? dest->GetParentCell() : dest->GetSaveParentCell()) : nullptr;
			if (!outside || outside->IsInteriorCell()) { return false; }
			auto* lock = a_door->GetLock();
			if (!lock) { return false; }
			// 1.3.2 (test 43be step 13): only the lock the PLUGIN gave this door - which a resident's AI package locks at the
			// plugin's level - is opened. A lock with no plugin lock record behind it, or at another level, was added at run
			// time by another mod or the console (a console lock on the outside door also locks this side) and is left alone.
			// Once per door and let-in: this runs every frame the crosshair rests on it.
			static std::pair<RE::FormID, RE::FormID> leftLogged{ 0, 0 };
			const auto id = a_door->GetFormID();
			const auto leaveAlone = [&](std::string a_why) {
				if (leftLogged != std::pair{ id, g_letIn.door })
				{
					leftLogged = { id, g_letIn.door };
					Event(std::format("way out: door {:08X} inside the let-in cell {:08X} is locked (level {}), {}; left as it is", id, g_letIn.cell, static_cast<int>(lock->baseLevel), a_why));
				}
				return false;
			};
			if (!g_pluginLocksBuilt) { return leaveAlone("no snapshot of the plugins' locks to tell whose lock it is"); }
			if (!g_pluginDoors.contains(id)) { return leaveAlone("the door was not loaded at data load, so its plugin lock is unknown"); }
			const auto it = g_pluginLocks.find(id);
			if (it == g_pluginLocks.end()) { return leaveAlone("its plugin gives it no lock (another mod or the console added it)"); }
			if (it->second != lock->baseLevel)
			{
				return leaveAlone(std::format("its plugin lock is level {} (another mod or the console changed it)", static_cast<int>(it->second)));
			}
			lock->SetLocked(false);
			Event(std::format("way out: door {:08X} inside the let-in cell {:08X} was locked by the game at its plugin's level {}; unlocked", id, g_letIn.cell, static_cast<int>(lock->baseLevel)));
			return true;
		}

		void UnmuteNags(const char* a_why)
		{
			if (g_muted.empty()) { return; }
			for (const auto& m : g_muted) { m.topic->numTopicInfos = m.count; }
			logger::debug("get-out nags back ({}): {} topic(s)", a_why, g_muted.size());
			g_muted.clear();
		}

		// Mutes every nag topic not muted yet, but a_except (the let-in line's own topic, while its Say is still picking).
		void MuteNags(RE::TESTopic* a_except)
		{
			if (!g_letIn.door) { return; }
			const bool first = g_muted.empty();
			std::size_t added = 0;
			for (auto* topic : g_nagTopics)
			{
				if (topic == a_except) { continue; }
				if (std::find_if(g_muted.begin(), g_muted.end(), [topic](const MutedTopic& m) { return m.topic == topic; }) != g_muted.end()) { continue; }
				g_muted.push_back({ topic, topic->numTopicInfos });
				topic->numTopicInfos = 0;
				++added;
			}
			if (first && added) { ++g_nagMutes; }
			if (added)
			{
				Event(std::format("get-out nags muted for the let-in of cell {:08X}: {} more topic(s), {} of {} now hold no lines{}", g_letIn.cell, added, g_muted.size(),
					g_nagTopics.size(), a_except && std::find(g_nagTopics.begin(), g_nagTopics.end(), a_except) != g_nagTopics.end() ? std::format(" (topic {:08X} follows in 3 s)", a_except->GetFormID()) : std::string()));
			}
		}

		// One of Knock's own Says on a muted topic (a refusal at another door while a let-in holds): the topic gets its lines
		// back for the Say and is muted again 3 seconds later, if the let-in still holds.
		void UnmuteForSay(RE::TESTopic* a_topic)
		{
			const auto it = std::find_if(g_muted.begin(), g_muted.end(), [a_topic](const MutedTopic& m) { return m.topic == a_topic; });
			if (it == g_muted.end()) { return; }
			a_topic->numTopicInfos = it->count;
			g_muted.erase(it);
			logger::debug("nag topic {:08X} given its lines back for Knock's own Say", a_topic->GetFormID());
			const auto door = g_letIn.door;
			std::thread([door]() {
				std::this_thread::sleep_for(std::chrono::milliseconds(3000));
				if (auto* tasks = SKSE::GetTaskInterface())
				{
					tasks->AddTask([door]() {
						if (door && g_letIn.door == door) { MuteNags(nullptr); }
					});
				}
			}).detach();
		}

		// At the let-in: all nags now but the let-in line's topic, which follows once its Say has run.
		void MuteNagsForLetIn()
		{
			MuteNags(g_letInTopic);
			const auto door = g_letIn.door;
			std::thread([door]() {
				std::this_thread::sleep_for(std::chrono::milliseconds(3000));
				if (auto* tasks = SKSE::GetTaskInterface())
				{
					tasks->AddTask([door]() {
						if (g_letIn.door == door) { MuteNags(nullptr); }
					});
				}
			}).detach();
		}

		void EndLetIn(const char* a_why)
		{
			UnmuteNags("the let-in ended");
			if (!g_letIn.door) { return; }
			auto* door = RE::TESForm::LookupByID<RE::TESObjectREFR>(g_letIn.door);
			auto* cell = RE::TESForm::LookupByID<RE::TESObjectCELL>(g_letIn.cell);
			auto* lock = door ? door->GetLock() : nullptr;
			// Locked again only if Knock unlocked it and it is still as Knock left it (1.3.2; until 1.3.1 it was locked whatever
			// had happened to it, so a door another mod had unlocked meanwhile was locked again).
			std::string what;
			if (!door) { what = "not found, nothing locked"; }
			else if (!g_letIn.weUnlocked) { what = "not unlocked by Knock, left as it is"; }
			else if (!lock) { what = "has no lock any more, left as it is"; }
			else if (door->IsLocked()) { what = std::format("already locked by something else (level {}), left as it is", static_cast<int>(lock->baseLevel)); }
			else if (lock->baseLevel != g_letIn.lockLevel)
			{
				what = std::format("lock changed by something else (level {} -> {}), left unlocked", static_cast<int>(g_letIn.lockLevel), static_cast<int>(lock->baseLevel));
			}
			else
			{
				lock->SetLocked(true);
				what = "locked again";
			}
			if (cell && !g_letIn.cellWasPublic) { cell->cellFlags.reset(RE::TESObjectCELL::Flag::kPublicArea); }
			Event(std::format("let-in over ({}): door {:08X} {}, cell {:08X} back to {}", a_why, g_letIn.door, what, g_letIn.cell, g_letIn.cellWasPublic ? "public" : "private"));
			g_letIn = {};
		}

		void BeginLetIn(RE::TESObjectREFR* a_door, const Home& a_home)
		{
			EndLetIn("another door");
			g_letIn.door = a_door->GetFormID();
			g_letIn.cell = a_home.cell->GetFormID();
			g_letIn.cellWasPublic = a_home.cell->cellFlags.any(RE::TESObjectCELL::Flag::kPublicArea);
			g_trespassBlockedThisLetIn = 0;
			g_trespassFlagClearedThisLetIn = 0;
			ApplyLetIn(true);
			MuteNagsForLetIn();
		}

		float Now()
		{
			auto* calendar = RE::Calendar::GetSingleton();
			return calendar ? calendar->GetCurrentGameTime() : 0.0F;
		}

		bool RefusalActive(RE::FormID a_door)
		{
			return g_refusal.door && g_refusal.door == a_door && (Now() - g_refusal.at) * 24.0F < static_cast<float>(settings::retryHours);
		}

		// The refusal box (Persuade, Intimidate) only while the one who refused is still inside: nobody home, no conversation.
		bool RefuserHome(RE::FormID a_door, const Home& a_home)
		{
			if (!RefusalActive(a_door)) { return false; }
			auto* speaker = RE::TESForm::LookupByID<RE::Actor>(g_refusal.speaker);
			return speaker && std::find(a_home.residents.begin(), a_home.residents.end(), speaker) != a_home.residents.end();
		}

		bool CanPick(RE::TESObjectREFR* a_door) { return a_door && a_door->GetLockLevel() != RE::LOCK_LEVEL::kRequiresKey; }

		const char* Label(Act a_act)
		{
			switch (a_act)
			{
			case Act::kKnock: return strings::TR("DSK_Knock", "Knock");
			case Act::kPersuade: return strings::TR("DSK_ChoicePersuade", "Persuade");
			case Act::kIntimidate: return strings::TR("DSK_ChoiceIntimidate", "Intimidate");
			case Act::kPick: return strings::TR("DSK_ChoicePick", "Pick the lock");
			case Act::kLeave: return strings::TR("DSK_ChoiceLeave", "Leave");
			case Act::kPeek: return strings::TR("DSK_ChoicePeek", "Peek through the keyhole");
			}
			return "?";
		}

		const char* ActName(Act a_act)
		{
			switch (a_act)
			{
			case Act::kKnock: return "knock";
			case Act::kPersuade: return "persuade";
			case Act::kIntimidate: return "intimidate";
			case Act::kPick: return "pick";
			case Act::kLeave: return "leave";
			case Act::kPeek: return "peek";
			}
			return "?";
		}

		void OnChoice(std::uint8_t a_button);

		// PEEK (the owner, 2026-11-06). With Take a Peek (Nexus 66908) loaded, the boxes offer its peek: the same function its
		// hold-Sneak and ability paths call, Keyhole_Exit.TakingAPeek() on its quest's player alias. It reads the crosshair for
		// the door and refuses a drawn weapon or a fight itself, with its own messages. Without it the choice is not shown.
		constexpr const char* kPeekPlugin = "Take A Peek - New Stealth Mechanic.esp";
		constexpr RE::FormID kPeekQuest = 0x802;  // Keyhole_Quest

		RE::TESQuest* PeekQuest()
		{
			static bool looked = false;
			static RE::TESQuest* quest = nullptr;
			if (!looked)
			{
				auto* data = RE::TESDataHandler::GetSingleton();
				if (!data) { return nullptr; }
				looked = true;
				quest = data->LookupForm<RE::TESQuest>(kPeekQuest, kPeekPlugin);
				logger::info("Take a Peek {}", quest ? "loaded: the knock boxes offer Peek" : "not loaded: no Peek choice");
			}
			return quest;
		}

		bool Peek()
		{
			auto* quest = PeekQuest();
			auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
			auto* policy = vm ? vm->GetObjectHandlePolicy() : nullptr;
			if (!quest || !policy) { return false; }
			for (auto* base : quest->aliases)
			{
				auto* alias = base ? skyrim_cast<RE::BGSRefAlias*>(base) : nullptr;
				if (!alias) { continue; }
				const RE::VMHandle handle = policy->GetHandleForObject(RE::BGSRefAlias::VMTYPEID, alias);
				if (handle == 0) { continue; }
				RE::BSTSmartPointer<RE::BSScript::Object> object;
				if (!vm->FindBoundObject(handle, "Keyhole_Exit", object) || !object) { continue; }
				auto args = RE::MakeFunctionArguments();
				RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> callback;
				return vm->DispatchMethodCall(handle, RE::BSFixedString("Keyhole_Exit"), RE::BSFixedString("TakingAPeek"), args, callback);
			}
			logger::warn("Take a Peek: no alias carries Keyhole_Exit; the peek was not sent");
			return false;
		}

		bool ShowBox(RE::TESObjectREFR* a_door, const std::string& a_body, std::vector<Act> a_acts)
		{
			// Signature from CommonLibSSE-NG 7.2's MessageBoxMenu::Create, the same function on every runtime: it reads
			// the buttons up to a nullptr and hands the callback the button's index plus the offset.
			using func_t = bool(const char*, void (*)(std::uint8_t), std::uint8_t, std::int32_t, std::int32_t, ...);
			static REL::Relocation<func_t> create{ RELOCATION_ID(51420, 52269) };

			std::array<const char*, 4> labels{ nullptr, nullptr, nullptr, nullptr };
			for (std::size_t i = 0; i < a_acts.size() && i < labels.size(); ++i) { labels[i] = Label(a_acts[i]); }
			if (a_acts.size() > labels.size()) { a_acts.resize(labels.size()); }
			g_choiceDoor = a_door->GetFormID();
			g_buttons = std::move(a_acts);
			const bool shown = create(a_body.c_str(), OnChoice, std::uint8_t{ 0 }, 0, 10, labels[0], labels[1], labels[2], labels[3], nullptr);
			if (!shown)
			{
				g_choiceDoor = 0;
				g_buttons.clear();
				logger::warn("the choice box for {:08X} did not open", a_door->GetFormID());
			}
			return shown;
		}

		std::string Place(RE::TESObjectREFR* a_door, const Home& a_home)
		{
			const char* place = a_home.cell ? a_home.cell->GetFullName() : nullptr;
			if (!place || !place[0]) { place = a_door->GetDisplayFullName(); }
			return place ? place : "";
		}

		// The first box: Knock, Pick the lock (not for a key-only lock), Leave.
		bool ShowChoice(RE::TESObjectREFR* a_door, const Home& a_home)
		{
			std::vector<Act> acts{ Act::kKnock };
			if (CanPick(a_door)) { acts.push_back(Act::kPick); }
			if (PeekQuest()) { acts.push_back(Act::kPeek); }
			acts.push_back(Act::kLeave);
			return ShowBox(a_door, std::format("{}\n{}", Place(a_door, a_home), strings::TR("DSK_ChoiceBody", "The door is locked.")), std::move(acts));
		}

		// After a refusal: what is left of Persuade and Intimidate, then Pick the lock and Leave.
		bool ShowRefusalBox(RE::TESObjectREFR* a_door, const Home& a_home)
		{
			std::vector<Act> acts;
			if (!g_refusal.triedPersuade) { acts.push_back(Act::kPersuade); }
			if (!g_refusal.triedIntimidate) { acts.push_back(Act::kIntimidate); }
			if (CanPick(a_door)) { acts.push_back(Act::kPick); }
			if (acts.size() < 3 && PeekQuest()) { acts.push_back(Act::kPeek); }  // the box holds four buttons, Leave included
			acts.push_back(Act::kLeave);
			auto* speaker = RE::TESForm::LookupByID<RE::Actor>(g_refusal.speaker);
			return ShowBox(a_door, std::format("{}\n{}", Place(a_door, a_home), WithName(strings::TR("DSK_RefusedBody", "{name} won't open the door."), speaker)), std::move(acts));
		}

		// A refusal's box comes up by itself once the spoken line has had time to play (the box would pause it). The next
		// press on the door shows it too, so walking away loses nothing.
		void ScheduleRefusalBox(RE::FormID a_door)
		{
			if (g_refusal.triedPersuade && g_refusal.triedIntimidate) { return; }
			std::thread([a_door]() {
				std::this_thread::sleep_for(std::chrono::milliseconds(2500));
				auto* tasks = SKSE::GetTaskInterface();
				if (!tasks) { return; }
				tasks->AddTask([a_door]() {
					if (!RefusalActive(a_door) || g_choiceDoor || g_passDoor == a_door) { return; }  // 1.3.6: not over a pick
					auto* ui = RE::UI::GetSingleton();
					if (!ui || ui->GameIsPaused() || ui->IsMenuOpen(RE::MessageBoxMenu::MENU_NAME) || ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME)) { return; }
					auto* player = RE::PlayerCharacter::GetSingleton();
					auto* door = RE::TESForm::LookupByID<RE::TESObjectREFR>(a_door);
					if (!player || !door || player->GetParentCell() != door->GetParentCell() || player->GetPosition().GetDistance(door->GetPosition()) > 400.0F) { return; }
					Home home;
					if (Classify(door, home) == Verdict::kHome && RefuserHome(a_door, home)) { ShowRefusalBox(door, home); }
				});
			}).detach();
		}

		void LetInNow(RE::TESObjectREFR* a_door, const Home& a_home, const Inputs& a_in, const char* a_key, const char* a_english, const char* a_how,
			std::optional<Speech> a_speech = std::nullopt)
		{
			++g_letIns;
			BeginLetIn(a_door, a_home);
			g_refusal = {};
			if (a_speech) { SaySpeech(a_door, *a_speech, a_in.speaker, g_letInTopic, a_how); }
			else { SayAs(a_door, g_letInTopic, a_in.speaker, a_how); }
			Notify(WithName(strings::TR(a_key, a_english), a_in.speaker).c_str());
			Event(std::format("{} on {:08X}: let in by {:08X} (speech {}, rank {}, {}{})", a_how, a_door->GetFormID(), a_in.speaker->GetFormID(), a_in.speech, a_in.rank,
				a_in.night ? "night" : "day", a_in.asleep ? ", woken" : ""));
			Dirty();   // the door's own prompt now: it is unlocked, and the next press opens it
		}

		void RefuseNow(RE::TESObjectREFR* a_door, const Inputs& a_in, const char* a_key, const char* a_english, const char* a_how,
			std::optional<Speech> a_speech = std::nullopt)
		{
			if (a_speech) { SaySpeech(a_door, *a_speech, a_in.speaker, g_refuseTopic, a_how); }
			else { SayAs(a_door, g_refuseTopic, a_in.speaker, a_how); }
			Notify(WithName(strings::TR(a_key, a_english), a_in.speaker).c_str());
			Event(std::format("{} on {:08X}: refused by {:08X} (speech {}, rank {}, {}{}, bounty {}, stolen {})", a_how, a_door->GetFormID(), a_in.speaker->GetFormID(), a_in.speech, a_in.rank,
				a_in.night ? "night" : "day", a_in.asleep ? ", woken" : "", a_in.bounty, a_in.stolen));
			ScheduleRefusalBox(a_door->GetFormID());
		}

		// THE KNOCK SOUND (the owner, 2026-11-08; modes 2026-11-09). Vanilla has no wood-door knock; the one knock-on-a-door
		// sound descriptor in Skyrim.esm is DRSStoneLabyrinthianKnock 10080A (found by script, 2026-11-08). Its file opens with
		// about 1.1 s of stone grinding before two knocks, which a player heard as kicking a huge metal door (Nexus, 2026-11-09).
		// [Sound] iKnockSound: 3 wood (default, see StartWoodKnock); 0 off; 1 sharp only = our own loose file, the vanilla file cut 5 ms before its first
		// knock (1.0994 s, found by waveform analysis) with a 5 ms fade-in, played by file path, no plugin; 2 full = the
		// vanilla descriptor in sKnockSound. CommonLibSSE-NG's BSSoundHandle has no seek or start offset, so the cut is a file.
		// Played at the door and following it, once per Knock, whoever is home.
		// The length the audio manager reports for a sound, or `a_known` (the file's own length, measured 2026-11-09) when it
		// reports nothing usable.
		float SoundSeconds(float a_reported, float a_known, const char* a_what)
		{
			const bool usable = a_reported >= 0.1F && a_reported <= 30.0F;
			logger::info("knock sound ({}): the audio manager reports {:.3f} s{}", a_what, a_reported, usable ? "" : std::format("; using the file's {:.3f} s", a_known));
			return usable ? a_reported : a_known;
		}

		// Plays the knock in the chosen mode; returns how long the answer waits, in seconds (0 = answer at once).
		float PlayKnock(RE::TESObjectREFR* a_door)
		{
			if (!a_door || settings::knockSoundMode == settings::kKnockOff) { return 0.0F; }
			if (settings::knockSoundMode == settings::kKnockWood)
			{
				StartWoodKnock(a_door);
				return g_wood ? kWoodKnockSeconds.back() + kAnswerBeatSeconds : 0.0F;
			}
			if (settings::knockSoundMode == settings::kKnockFull)
			{
				float seconds = 0.0F;
				if (!g_knockSound || !PlayDescriptorAt(a_door, g_knockSound, std::format("full, descriptor {:08X}", g_knockSound->GetFormID()), &seconds)) { return 0.0F; }
				return SoundSeconds(seconds, 4.640F, "full");   // DRS_Stone_Labyrinthian_Knock.wav is 4.640 s
			}
			auto* audio = RE::BSAudioManager::GetSingleton();
			if (!audio) { return 0.0F; }
			RE::BSSoundHandle handle;
			bool built = false;
			std::string what;
			{
				if (!g_sharpReady) { return 0.0F; }
				constexpr std::uint32_t kFlags = 0x1A;     // the flags the descriptor path defaults to
				constexpr std::uint32_t kPriority = 128;   // a sound descriptor's default priority
#if RUNTIME_LINE == 17
				audio->GetSoundHandleByFile(handle, g_sharpId, kFlags, kPriority);
#else
				audio->BuildSoundDataFromFile(handle, g_sharpId, kFlags, kPriority);
#endif
				built = handle.IsValid();
				what = std::format("sharp only, file {}", g_sharpPath);
			}
			if (!built || !handle.IsValid())
			{
				logger::warn("knock sound ({}): the audio manager built no sound", what);
				return 0.0F;
			}
			handle.SetPosition(a_door->GetPosition());
			if (auto* node = a_door->Get3D()) { handle.SetObjectToFollow(node); }
			const bool played = handle.Play();
			if (played) { ++g_knockSounds; }
			Event(std::format("knock sound ({}) at door {:08X}: {}", what, a_door->GetFormID(), played ? "playing" : "NOT played"));
			if (!played) { return 0.0F; }
			return SoundSeconds(static_cast<float>(handle.GetDuration()) / 1000.0F, 3.539F, "sharp only");   // DSK_Knock_Sharp.wav is 3.539 s
		}

		// Which path form BSResource::ID::GenerateFromPath wants for a sound file is not documented, so it is read from the game:
		// the vanilla knock descriptor 10080A holds the ID of DRS_Stone_Labyrinthian_Knock.wav, and the candidate form whose
		// generated ID equals it is the form used for our own file.
		void ResolveSharpKnock()
		{
			g_sharpReady = false;
			const std::string rel = settings::kKnockSharpFile;   // Sound/FX/DynamicSimpleKnock/DSK_Knock_Sharp.wav, written with backslashes
			const std::string relNoSound = rel.substr(std::string("Sound\\").size());
			const std::array<std::pair<std::string, std::string>, 3> forms{ {
				{ "Sound\\FX\\DRS\\Labyrinthian\\DRS_Stone_Labyrinthian_Knock.wav", rel },
				{ "FX\\DRS\\Labyrinthian\\DRS_Stone_Labyrinthian_Knock.wav", relNoSound },
				{ "Data\\Sound\\FX\\DRS\\Labyrinthian\\DRS_Stone_Labyrinthian_Knock.wav", "Data\\" + rel },
			} };
			const RE::BGSStandardSoundDef* vanilla = nullptr;
			if (auto* dh = RE::TESDataHandler::GetSingleton())
			{
				if (auto* form = dh->LookupForm<RE::BGSSoundDescriptorForm>(0x10080A, "Skyrim.esm"); form && form->soundDescriptor)
				{
					vanilla = skyrim_cast<RE::BGSStandardSoundDef*>(form->soundDescriptor);
				}
			}
			std::string chosen;
			if (vanilla && !vanilla->soundFiles.empty())
			{
				const auto& want = vanilla->soundFiles[0];
				for (const auto& [probe, ours] : forms)
				{
					RE::BSResource::ID id{};
					id.GenerateFromPath(probe.c_str());
					const bool match = id.file == want.file && id.dir == want.dir && std::memcmp(id.ext, want.ext, sizeof(id.ext)) == 0;
					logger::info("[Sound] path form \"{}\": ID {:08X}/{:08X} vs vanilla {:08X}/{:08X}: {}", probe, id.dir, id.file, want.dir, want.file, match ? "MATCH" : "no");
					if (match && chosen.empty()) { chosen = ours; }
				}
			}
			if (chosen.empty())
			{
				chosen = rel;
				logger::warn("[Sound] no path form matched the vanilla knock's file ID (descriptor {}); using \"{}\"", vanilla ? "found" : "not found", chosen);
			}
			const auto onDisk = std::filesystem::current_path() / "Data" / rel;
			std::error_code ec;
			if (!std::filesystem::exists(onDisk, ec))
			{
				logger::warn("[Sound] sharp knock file {} is missing; \"sharp only\" plays nothing. Reinstall the mod.", onDisk.string());
			}
			g_sharpId = {};
			g_sharpId.GenerateFromPath(chosen.c_str());
			g_sharpPath = chosen;
			g_sharpReady = true;
			logger::info("[Sound] sharp knock: file \"{}\" (ID {:08X}/{:08X})", chosen, g_sharpId.dir, g_sharpId.file);
		}

		// Knock, Persuade or Intimidate on a door the rule has called a home. Nothing here opens the door by itself: a let-in
		// unlocks it and the player's next press goes through it.
		void Answer(RE::TESObjectREFR* a_door, const Home& a_home, Act a_act)
		{
			const auto in = Gather(a_home);
			if (!in.speaker)
			{
				++g_nobody;
				Notify(strings::TR("DSK_NoAnswer", "No one's home. Come back later."));
				Event(std::format("{} on {:08X}: nobody home in cell {:08X} (no living resident in it now): no answer, no voice", ActName(a_act), a_door->GetFormID(), a_home.cell->GetFormID()));
				return;
			}
			const auto v = Judge(in);
			g_lastDecision = DecisionJson(ActName(a_act), in, v);
			logger::info("decision ({} found by: {}, {} candidate(s)): {}", ActName(a_act), a_home.method, a_home.residents.size(), g_lastDecision);

			if (a_act == Act::kKnock)
			{
				++g_knocks;
				if (v.knock)
				{
					if (in.asleep) { LetInNow(a_door, a_home, in, "DSK_MsgWokeLetIn", "You woke {name}, who unlocks the door.", v.friendly ? "knock, friend" : "knock"); }
					else { LetInNow(a_door, a_home, in, "DSK_MsgLetIn", "{name} unlocks the door.", v.friendly ? "knock, friend" : "knock"); }
					return;
				}
				++g_refused;
				if (!RefusalActive(a_door->GetFormID())) { g_refusal = {}; }
				g_refusal.door = a_door->GetFormID();
				g_refusal.speaker = in.speaker->GetFormID();
				g_refusal.at = Now();
				if (in.asleep) { RefuseNow(a_door, in, "DSK_MsgWokeRefused", "You woke {name}, who won't let you in.", "knock"); }
				else { RefuseNow(a_door, in, "DSK_MsgRefused", "{name} won't let you in.", "knock"); }
				return;
			}

			const bool persuade = a_act == Act::kPersuade;
			if (persuade) { g_refusal.triedPersuade = true; }
			else { g_refusal.triedIntimidate = true; }
			g_refusal.door = a_door->GetFormID();
			g_refusal.speaker = in.speaker->GetFormID();
			if (persuade ? v.persuade : v.intimidate)
			{
				if (persuade) { ++g_persuaded; LetInNow(a_door, a_home, in, "DSK_MsgPersuaded", "{name} is persuaded and unlocks the door.", "persuade", Speech::kPersuaded); }
				else { ++g_intimidated; LetInNow(a_door, a_home, in, "DSK_MsgIntimidated", "{name} backs down and unlocks the door.", "intimidate", Speech::kIntimidated); }
				return;
			}
			if (persuade) { ++g_notPersuaded; RefuseNow(a_door, in, "DSK_MsgNotPersuaded", "{name} is not persuaded.", "persuade", Speech::kNotPersuaded); }
			else { ++g_notIntimidated; RefuseNow(a_door, in, "DSK_MsgNotIntimidated", "{name} is not afraid of you.", "intimidate", Speech::kNotIntimidated); }
		}

		void Attempt(RE::TESObjectREFR* a_door, const Home& a_home, Act a_act)
		{
			if (a_act == Act::kKnock)
			{
				if (g_answer)
				{
					Event(std::format("knock on {:08X} ignored: still knocking on {:08X}, its answer is pending", a_door->GetFormID(), g_answer->door));
					return;
				}
				const float wait = PlayKnock(a_door);
				if (wait > 0.0F)
				{
					g_answer = PendingAnswer{ a_door->GetFormID(), wait, 0.0F };
					Event(std::format("knock on {:08X}: the answer comes in {:.2f} s, when the knock has finished", a_door->GetFormID(), wait));
					return;
				}
			}
			Answer(a_door, a_home, a_act);
		}

		void TickPendingAnswer(RE::PlayerCharacter* a_player, float a_delta)
		{
			if (!g_answer || !a_player) { return; }
			auto& p = *g_answer;
			auto* door = RE::TESForm::LookupByID<RE::TESObjectREFR>(p.door);
			if (!door || a_player->GetParentCell() != door->GetParentCell() || a_player->GetPosition().GetDistance(door->GetPosition()) > 400.0F)
			{
				Event(std::format("knock on {:08X}: the player left before the answer; answer cancelled", p.door));
				g_answer.reset();
				return;
			}
			p.elapsed += a_delta;
			if (p.elapsed < p.wait) { return; }
			g_answer.reset();
			g_tableBuilt = false;   // who is in memory at this moment
			Home home;
			const auto verdict = Classify(door, home);
			if (verdict != Verdict::kHome)
			{
				Event(std::format("knock on {:08X}: answer dropped: {}", door->GetFormID(), Name(verdict)));
				return;
			}
			Answer(door, home, Act::kKnock);
		}

		// Runs the game's own activation of the door, past our hooks (g_passDoor): the game's lock path runs.
		// 1.3.1 (2026-11-11, test fb81): through the PLAYER's activation (PlayerCharacter::ActivatePickRef - the crosshair
		// reference) when the door is still under the crosshair, which it is right after the box. Perk Activate entry points
		// (ESO Lockpick Menu's RunImmediately + ReplaceDefault lockpick perk, Ordinator's Bypass Lock choice) run on that path,
		// not inside TESObjectREFR::ActivateRef: `<door>.activate player` from the console brought up our own box, and Pick
		// the lock through ActivateRef never reached ESO's lockpicking. ActivateRef stays the fallback for a door no longer
		// under the crosshair.
		void PassToGame(RE::TESObjectREFR* a_door)
		{
			auto* player = RE::PlayerCharacter::GetSingleton();
			if (!a_door || !player) { return; }
			g_passDoor = a_door->GetFormID();
			g_passLeft = kPassWindow;
			auto* pick = RE::CrosshairPickData::GetSingleton();
			const auto target = pick ? reinterpret_cast<const RE::ObjectRefHandle*>(reinterpret_cast<std::uintptr_t>(pick) + 0x4)->get() : RE::NiPointer<RE::TESObjectREFR>();
			if (target && target.get() == a_door)
			{
				Event(std::format("pick: {:08X} handed to the player's own activation (perks run)", a_door->GetFormID()));
				player->ActivatePickRef();
			}
			else
			{
				Event(std::format("pick: {:08X} is not under the crosshair; the door's own activation", a_door->GetFormID()));
				a_door->ActivateRef(player, 0, nullptr, 1, false);
			}
			// The pass stays open (TickPass closes it): what the game or a perk does with this door next is the game's.
			Event(std::format("pick: {:08X} pass window open for {:.1f} s of play time", a_door->GetFormID(), kPassWindow));
		}

		// True for the door Pick the lock handed to the game, while its pass window is open. Called once per press or
		// activation (never per frame), so each is logged.
		bool Passed(RE::FormID a_id, const char* a_where)
		{
			if (!a_id || a_id != g_passDoor) { return false; }
			Event(std::format("{} on {:08X} inside the pass window ({:.2f} s left): to the game", a_where, a_id, g_passLeft));
			return true;
		}

		// Counts the pass window down in play time only: while a pausing menu is up (the perk's choice box, the lockpicking
		// menu, any message box) the window holds.
		void TickPass(float a_delta)
		{
			if (!g_passDoor) { return; }
			auto* ui = RE::UI::GetSingleton();
			if (ui && (ui->GameIsPaused() || ui->IsMenuOpen(RE::MessageBoxMenu::MENU_NAME) || ui->IsMenuOpen(RE::LockpickingMenu::MENU_NAME))) { return; }
			g_passLeft -= a_delta;
			if (g_passLeft <= 0.0F)
			{
				Event(std::format("pick: pass window on {:08X} closed", g_passDoor));
				g_passDoor = 0;
				g_passLeft = 0.0F;
			}
		}

		void Run(RE::FormID a_id, Act a_act)
		{
			auto* door = RE::TESForm::LookupByID<RE::TESObjectREFR>(a_id);
			if (!door) { return; }
			if (a_act == Act::kLeave) { return; }
			if (a_act == Act::kPeek)
			{
				Event(std::format("player chose to peek through {:08X}: {}", a_id, Peek() ? "sent to Take a Peek" : "not sent"));
				return;
			}
			if (a_act == Act::kPick)
			{
				Event(std::format("player chose to pick {:08X}", a_id));
				PassToGame(door);
				return;
			}
			g_tableBuilt = false;   // who is in memory at this moment
			Home home;
			const auto verdict = Classify(door, home);
			if (verdict != Verdict::kHome)
			{
				Event(std::format("{} on {:08X} dropped: {}", ActName(a_act), a_id, Name(verdict)));
				return;
			}
			Attempt(door, home, a_act);
		}

		void OnChoice(std::uint8_t a_button)
		{
			const RE::FormID id = g_choiceDoor;
			const auto buttons = g_buttons;
			g_choiceDoor = 0;
			g_buttons.clear();
			auto* tasks = SKSE::GetTaskInterface();
			if (!id || !tasks || a_button >= buttons.size()) { return; }
			const Act act = buttons[a_button];
			// After the box has closed, on the main thread.
			tasks->AddTask([id, act]() { Run(id, act); });
		}

		struct DoorHooks
		{
			// CommonLibSSE-NG names this argument a_activator. It must be the door's reference for this to do anything, so it
			// is checked against this door's own form, and anything else takes the game's own text.
			static bool GetActivateText(RE::TESObjectDOOR* a_this, RE::TESObjectREFR* a_ref, RE::BSString& a_dst)
			{
				if (a_ref && a_ref->GetBaseObject() == a_this)
				{
					UnlockWayOut(a_ref);
					const auto id = a_ref->GetFormID();
					Home home;
					const auto verdict = Classify(a_ref, home);
					// 1.3.4 (Requiem report 2026-11-14): the first time this session a door gets a verdict, at info, so a default-level log
					// says whether the prompt hook was asked for a door at all, and what the rule decided; repeats stay at debug.
					if (g_promptVerdictLogged.insert((static_cast<std::uint64_t>(id) << 8) | static_cast<std::uint64_t>(verdict)).second)
					{
						logger::info("prompt on {:08X}: {} (first time this session)", id, Name(verdict));
					}
					else { logger::debug("prompt on {:08X}: {}", id, Name(verdict)); }
					// Once per door looked at (this runs every frame the crosshair rests on it).
					static RE::FormID publicLogged = 0;
					if (verdict == Verdict::kPublic && publicLogged != id)
					{
						publicLogged = id;
						Event(std::format("door {:08X} leads to a public place (cell {:08X} {}): {}; Knock steps aside, the game's own lock applies", id,
							home.cell ? home.cell->GetFormID() : 0, home.cell && home.cell->GetFormEditorID() ? home.cell->GetFormEditorID() : "",
							home.publicWhy ? home.publicWhy : "?"));
					}
					else if (verdict != Verdict::kPublic && publicLogged == id) { publicLogged = 0; }
					if (verdict == Verdict::kHome)
					{
						g_promptDoor = id;
						++g_promptsShown;
						const char* name = home.cell ? home.cell->GetFullName() : nullptr;
						if (!name || !name[0]) { name = a_ref->GetDisplayFullName(); }
						const char* word = strings::TR("DSK_Knock", "Knock");
						a_dst = (g_simpleActivate ? std::format("{}: {}", word, name ? name : "") : std::format("{}\n{}", word, name ? name : "")).c_str();
						return true;
					}
					if (g_promptDoor == id) { g_promptDoor = 0; }
				}
				// The other caller (CommonLibSSE-NG's name for this argument is a_activator): asked with the player while the HUD
				// shows Knock on a reference of this door, the answer is the one word, so a box that labels the door's own
				// activation with it (a perk's activate-choice box, see ActivateChoiceHooks) says Knock. Logged to find out.
				if (a_ref && a_ref->IsPlayerRef() && g_promptDoor)
				{
					auto* door = RE::TESForm::LookupByID<RE::TESObjectREFR>(g_promptDoor);
					Home home;
					if (door && door->GetBaseObject() == a_this && Classify(door, home) == Verdict::kHome)
					{
						logger::info("GetActivateText on door form {:08X} asked with the player while {:08X} shows Knock: answered Knock", a_this->GetFormID(), g_promptDoor);
						a_dst = strings::TR("DSK_Knock", "Knock");
						return true;
					}
				}
				return _GetActivateText(a_this, a_ref, a_dst);
			}

			// The player's press. Through the HUD's prompt (g_promptDoor), or through the default activation of a perk's
			// activate-choice box answered for this door (g_choiceRunDoor: Ordinator's Bypass Lock and the like add a choice
			// on locked doors, and the engine then asks the player before the door's own Activate runs).
			static bool Activate(RE::TESObjectDOOR* a_this, RE::TESObjectREFR* a_target, RE::TESObjectREFR* a_activator, std::uint8_t a_arg3, RE::TESBoundObject* a_object, std::int32_t a_count)
			{
				if (a_activator && a_activator->IsPlayerRef()) { UnlockWayOut(a_target); }
				const RE::FormID id = a_target ? a_target->GetFormID() : 0;
				if (a_target && a_activator && a_activator->IsPlayerRef() && (id == g_promptDoor || id == g_choiceRunDoor) &&
					!Passed(id, id == g_choiceRunDoor ? "the perk choice box's activation" : "activation"))
				{
					Home home;
					if (Classify(a_target, home) == Verdict::kHome &&
						(RefuserHome(id, home) ? ShowRefusalBox(a_target, home) : ShowChoice(a_target, home)))
					{
						if (id == g_choiceRunDoor)
						{
							++g_perkDefaultKnock;
							Event(std::format("the perk choice box's own activation of {:08X} opened the knock box", id));
						}
						return true;
					}
				}
				return _Activate(a_this, a_target, a_activator, a_arg3, a_object, a_count);
			}

			static inline REL::Relocation<decltype(GetActivateText)> _GetActivateText;
			static inline REL::Relocation<decltype(Activate)> _Activate;
		};

		// PERK ACTIVATE CHOICES (Nexus report 2026-11-08: no Knock with Ordinator's Bypass Lock). Ordinator 9.35.0 overrides
		// Skyrim.esm PERK 058209 (Unbreakable, renamed Seen This Before) with an Activate entry point (14), function Add
		// Activate Choice (9), label "Bypass Lock", flags 0 (neither Run Immediately nor Replace Default), on a target that is
		// GetLocked == 1 and GetLockLevel <= 75 - so every locked, pickable door (read from the plugin, 2026-11-08). With
		// such a choice the player's press first shows the engine's choice box, answered by an ActivateChoiceMenuCallbackFunctor
		// (vtable slot 1, Run(button); the reference's handle at +0x10). Its default activation then runs the door's own
		// Activate. While the box answers for a door, that door is g_choiceRunDoor, so Activate shows the knock box for it as
		// for a press through the HUD; the perk's own choices run untouched, here and on every other door.
		struct ActivateChoiceHooks
		{
			static void Run(RE::IMessageBoxCallback* a_this, std::uint8_t a_button)
			{
				const auto base = reinterpret_cast<std::uintptr_t>(a_this);
				const auto handle = *reinterpret_cast<RE::ObjectRefHandle*>(base + 0x10);
				const auto extra = *reinterpret_cast<std::uint32_t*>(base + 0x14);
				const auto ref = handle.get();
				const RE::FormID id = ref ? ref->GetFormID() : 0;
				++g_perkChoiceRuns;
				Event(std::format("perk activate-choice box answered: button {} for {:08X} (+0x14 = {})", a_button, id, extra));
				const RE::FormID before = g_choiceRunDoor;
				g_choiceRunDoor = id;
				_Run(a_this, a_button);
				g_choiceRunDoor = before;
			}
			static inline REL::Relocation<decltype(Run)> _Run;
		};

		// THE ACTIVATE BUTTON ITSELF (Nexus report 2026-11-11, Dutz14: with ESO Lockpick Menu "it goes straight to lockpicking
		// minigame instead every single time"). ESO Lockpick Menu 1.07's TES4LockpickMenu.esl gives the player perk
		// SKYBUILockpickPerk (000872): an Activate entry point, Add Activate Choice with RunImmediately + ReplaceDefault,
		// priority 250, on a target with GetLocked == 1 and GetLockLevel <= 100 (read from the plugin, 2026-11-11). The engine
		// runs such a choice inside TESObjectREFR::ActivateRef, before the door's own Activate (slot 0x37), and replaces it - so
		// DoorHooks::Activate is never called (repro 3a4c: no Activate line in the log on the press). Any lockpick mod made the
		// same way does this. So the press is taken one step earlier, in the player's ActivateHandler (vtable slot 4,
		// ProcessButton), before ActivateRef and its perks: when the door under the crosshair shows Knock, the press opens the
		// knock box and goes no further. Its release is held back with it. "Pick the lock" in the box passes the door to the game
		// (g_passDoor), whose ActivateRef then runs every perk as before - ESO's lockpicking included. Every other press, and a
		// door the rule does not offer Knock on (sneaking, a key held, a dungeon), goes to the game untouched.
		struct InputHooks
		{
			static void ProcessButton(RE::ActivateHandler* a_this, RE::ButtonEvent* a_event, RE::PlayerControlsData* a_data)
			{
				if (a_event && a_event->IsDown())
				{
					t_swallowRelease = false;
					if (TakePress())
					{
						t_swallowRelease = true;
						return;
					}
				}
				else if (a_event && t_swallowRelease && !a_event->IsPressed())
				{
					t_swallowRelease = false;
					return;
				}
				else if (a_event && t_swallowRelease) { return; }  // held while the box opens: none of it reaches the game
				_ProcessButton(a_this, a_event, a_data);
			}

			// 1.3.4 (Nexus report 2026-11-14, Mirax with Requiem: vanilla prompt, the press went straight to lockpicking). The press
			// is decided from the crosshair door itself, by the rule, and no longer needs the prompt hook (DoorHooks::GetActivateText)
			// to have named the door first (g_promptDoor). A perk Activate entry with Run Immediately AND a button label is suspected
			// to make the HUD take the prompt text from the perk without asking the door form, so g_promptDoor was never set and every
			// press went to the game (falsification episode 137, not yet observed). When the prompt hook did name the door, nothing
			// changes; when it did not, the press is still taken, and that is logged once per door per session at info.
			static bool TakePress()
			{
				if (!settings::enabled) { return false; }
				auto* pick = RE::CrosshairPickData::GetSingleton();
				// the crosshair's reference: the handle at +0x04 on SE and AE alike (target / target[0]; the two CommonLibSSE-NG
				// builds this mod compiles against name the member differently)
				const auto target = pick ? reinterpret_cast<const RE::ObjectRefHandle*>(reinterpret_cast<std::uintptr_t>(pick) + 0x4)->get() : RE::NiPointer<RE::TESObjectREFR>();
				if (!target) { return false; }
				const RE::FormID id = target->GetFormID();
				auto* base = target->GetBaseObject();
				if (!base || !base->Is(RE::FormType::Door)) { return false; }
				if (Passed(id, "the Activate button")) { return false; }
				Home home;
				const auto verdict = Classify(target.get(), home);
				if (verdict != Verdict::kHome)
				{
					logger::debug("press on {:08X}: {}; the game's own activation", id, Name(verdict));
					return false;
				}
				const bool viaPrompt = id == g_promptDoor;
				const bool shown = RefuserHome(id, home) ? ShowRefusalBox(target.get(), home) : ShowChoice(target.get(), home);
				if (shown)
				{
					++g_buttonKnocks;
					if (!viaPrompt && g_foreignPromptLogged.insert(id).second)
					{
						logger::info("door {:08X}: the prompt was drawn by something else (a perk entry?); Knock took the press (classify: {})", id, Name(verdict));
					}
					Event(std::format("the Activate button on {:08X} opened the knock box (ahead of ActivateRef and its perks{})", id, viaPrompt ? "" : "; Knock's prompt hook was not asked for it"));
				}
				return shown;
			}

			static inline bool t_swallowRelease = false;
			static inline REL::Relocation<decltype(ProcessButton)> _ProcessButton;
		};

		struct Sinks :
			public RE::BSTEventSink<RE::MenuOpenCloseEvent>,
			public RE::BSTEventSink<RE::TESTopicInfoEvent>
		{
			// A watch for the mute: any line of a nag topic begun while muted is logged and counted (it should never happen).
			RE::BSEventNotifyControl ProcessEvent(const RE::TESTopicInfoEvent* a_event, RE::BSTEventSource<RE::TESTopicInfoEvent>*) override
			{
				if (!a_event || g_muted.empty() || a_event->type != RE::TESTopicInfoEvent::TopicInfoEventType::kTopicBegin) { return RE::BSEventNotifyControl::kContinue; }
				auto* info = RE::TESForm::LookupByID<RE::TESTopicInfo>(a_event->topicInfoFormID);
				auto* topic = info ? info->parentTopic : nullptr;
				if (topic && std::find(g_nagTopics.begin(), g_nagTopics.end(), topic) != g_nagTopics.end())
				{
					++g_nagLeaks;
					Event(std::format("get-out nag LEAKED while muted: info {:08X} of topic {:08X} by {:08X}", a_event->topicInfoFormID, topic->GetFormID(),
						a_event->speakerRef ? a_event->speakerRef->GetFormID() : 0));
				}
				return RE::BSEventNotifyControl::kContinue;
			}

			static Sinks* Get()
			{
				static Sinks sinks;
				return &sinks;
			}

			RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
			{
				if (a_event && !a_event->opening && g_letIn.door && a_event->menuName == RE::LoadingMenu::MENU_NAME)
				{
					auto* player = RE::PlayerCharacter::GetSingleton();
					auto* cell = player ? player->GetParentCell() : nullptr;
					if (cell && !cell->IsInteriorCell()) { EndLetIn("the player is outside"); }
				}
				return RE::BSEventNotifyControl::kContinue;
			}
		};
	}

	void SnapshotPublicCells()
	{
		g_publicCells.clear();
		g_publicCellsBuilt = false;
		auto* data = RE::TESDataHandler::GetSingleton();
		if (!data)
		{
			logger::warn("public places: no data handler at kDataLoaded; the live PublicArea flag will be read instead");
			return;
		}
		std::uint32_t interiors = 0;
		for (auto* cell : data->interiorCells)
		{
			if (!cell) { continue; }
			++interiors;
			if (cell->cellFlags.any(RE::TESObjectCELL::Flag::kPublicArea)) { g_publicCells.insert(cell->GetFormID()); }
		}
		g_publicCellsBuilt = true;
		logger::info("public places: {} of {} interior cells are PublicArea in the plugins (inns by LocTypeInn; PublicArea houses stay homes)", g_publicCells.size(), interiors);
	}

	void SnapshotPluginLocks()
	{
		g_pluginLocks.clear();
		g_pluginDoors.clear();
		g_pluginLocksBuilt = false;
		const auto& [map, lock] = RE::TESForm::GetAllForms();
		if (!map)
		{
			logger::warn("way out: the game's form table is not available at kDataLoaded; locked doors out of a let-in house will be left as they are");
			return;
		}
		RE::BSReadLockGuard guard{ lock };
		for (auto& [id, form] : *map)
		{
			if (!form || form->GetFormType() != RE::FormType::Reference) { continue; }
			auto* ref = form->As<RE::TESObjectREFR>();
			auto* base = ref ? ref->GetBaseObject() : nullptr;
			if (!base || base->GetFormType() != RE::FormType::Door) { continue; }
			g_pluginDoors.insert(id);
			if (auto* doorLock = ref->GetLock()) { g_pluginLocks.emplace(id, doorLock->baseLevel); }
		}
		g_pluginLocksBuilt = true;
		logger::info("way out: {} door references loaded at data load, {} with a lock record in their plugin", g_pluginDoors.size(), g_pluginLocks.size());
	}

	void Install()
	{
		REL::Relocation<std::uintptr_t> vtable{ RE::VTABLE_TESObjectDOOR[0] };
		DoorHooks::_Activate = vtable.write_vfunc(0x37, DoorHooks::Activate);
		DoorHooks::_GetActivateText = vtable.write_vfunc(0x4C, DoorHooks::GetActivateText);
		logger::info("door hooks: Activate (slot 0x37) was at {:X}, GetActivateText (slot 0x4C) was at {:X}", DoorHooks::_Activate.address(), DoorHooks::_GetActivateText.address());

		REL::Relocation<std::uintptr_t> choice{ RE::VTABLE___ActivateChoiceMenuCallbackFunctor[0] };
		ActivateChoiceHooks::_Run = choice.write_vfunc(0x1, ActivateChoiceHooks::Run);
		logger::info("perk activate-choice box hook: Run (slot 1) was at {:X}", ActivateChoiceHooks::_Run.address());

#if RUNTIME_LINE == 17
		// Skyrim 1.7 put two new functions at slots 4 and 5 of every player input handler's vtable, so ProcessButton moved to
		// slot 6; CommonLibSSE-NG 7.2 still names slot 4 (Walk or Run for Controller, 2026-11-08; gate rule input-handler-vfunc-slot4-wrong-on-17).
		constexpr std::size_t kProcessButtonSlot = 6;
#else
		constexpr std::size_t kProcessButtonSlot = 4;
#endif
		REL::Relocation<std::uintptr_t> activateHandler{ RE::VTABLE_ActivateHandler[0] };
		InputHooks::_ProcessButton = activateHandler.write_vfunc(kProcessButtonSlot, InputHooks::ProcessButton);
		logger::info("activate button hook: ActivateHandler::ProcessButton (slot {}) was at {:X}", kProcessButtonSlot, InputHooks::_ProcessButton.address());

		REL::Relocation<std::uintptr_t> character{ RE::VTABLE_Character[0] };
		TrespassHooks::_Character = character.write_vfunc(0xD7, TrespassHooks::Character);
		REL::Relocation<std::uintptr_t> player{ RE::VTABLE_PlayerCharacter[0] };
		TrespassHooks::_Player = player.write_vfunc(0xD7, TrespassHooks::Player);
		PlayerHooks::_Update = player.write_vfunc(0xAD, PlayerHooks::Update);
		logger::info("player hook: Update (slot 0xAD) was at {:X}", PlayerHooks::_Update.address());
		logger::info("trespass hooks: InitiateTresPassPackage (slot 0xD7) on Character was at {:X}, on PlayerCharacter at {:X}", TrespassHooks::_Character.address(), TrespassHooks::_Player.address());

		if (auto* ui = RE::UI::GetSingleton())
		{
			ui->AddEventSink<RE::MenuOpenCloseEvent>(Sinks::Get());
		}
		else
		{
			logger::error("the UI singleton is not ready; a let-in will only end at the next knock");
		}

		if (auto* events = RE::ScriptEventSourceHolder::GetSingleton()) { events->AddEventSink<RE::TESTopicInfoEvent>(Sinks::Get()); }

		g_simpleActivate = GetModuleHandleW(L"po3_SimpleActivateSKSE") != nullptr;
		logger::info("Simple Activate {}: the prompt is {}", g_simpleActivate ? "is loaded" : "is not loaded", g_simpleActivate ? "one line" : "two lines");
	}

	void ResolveExclusions()
	{
		g_excludedIDs.clear();
		g_excludedEditorIDs.clear();
		g_excludedUnresolved = 0;
		auto* dh = RE::TESDataHandler::GetSingleton();
		for (const auto& entry : settings::exclusions)
		{
			if (const auto bar = entry.find('|'); bar != std::string::npos)
			{
				RE::FormID id = 0;
				try { id = static_cast<RE::FormID>(std::stoul(entry.substr(bar + 1), nullptr, 16)); }
				catch (...) { logger::warn("exclusion \"{}\": the form ID is not a number", entry); }
				const auto full = (dh && id) ? dh->LookupFormID(id & 0x00FFFFFF, entry.substr(0, bar)) : 0;
				if (full) { g_excludedIDs.insert(full); }
				else { ++g_excludedUnresolved; logger::debug("exclusion \"{}\": not in this load order", entry); }
			}
			else
			{
				g_excludedEditorIDs.insert(Lower(entry));
				if (auto* form = RE::TESForm::LookupByEditorID(entry)) { g_excludedIDs.insert(form->GetFormID()); }
			}
		}
		logger::info("exclusions: {} forms, {} editor IDs, {} not in this load order", g_excludedIDs.size(), g_excludedEditorIDs.size(), g_excludedUnresolved);

		// The two voiced topics, "Plugin|0xID".
		const auto topic = [dh](const std::string& a_entry, const char* a_what) -> RE::TESTopic* {
			const auto bar = a_entry.find('|');
			if (!dh || bar == std::string::npos)
			{
				logger::warn("[Voice] {} \"{}\" is not Plugin|0xID; that line is not spoken", a_what, a_entry);
				return nullptr;
			}
			RE::FormID id = 0;
			try { id = static_cast<RE::FormID>(std::stoul(a_entry.substr(bar + 1), nullptr, 16)); }
			catch (...)
			{
				logger::warn("[Voice] {} \"{}\": the form ID is not a number", a_what, a_entry);
				return nullptr;
			}
			auto* form = dh->LookupForm<RE::TESTopic>(id & 0x00FFFFFF, a_entry.substr(0, bar));
			if (!form) { logger::warn("[Voice] {} \"{}\" is not a dialogue topic in this load order; that line is not spoken", a_what, a_entry); }
			else { logger::info("[Voice] {}: topic {:08X}", a_what, form->GetFormID()); }
			return form;
		};
		g_letInTopic = topic(settings::letInTopic, "let in");
		g_refuseTopic = topic(settings::refuseTopic, "refuse");

		// The knock sound, "Plugin|0xID" of a sound descriptor; empty = none.
		g_knockSound = nullptr;
		if (const auto& s = settings::knockSound; !s.empty())
		{
			const auto bar = s.find('|');
			RE::FormID id = 0;
			try { id = bar == std::string::npos ? 0 : static_cast<RE::FormID>(std::stoul(s.substr(bar + 1), nullptr, 16)); }
			catch (...) { id = 0; }
			g_knockSound = (dh && id) ? dh->LookupForm<RE::BGSSoundDescriptorForm>(id & 0x00FFFFFF, s.substr(0, bar)) : nullptr;
			if (g_knockSound) { logger::info("[Sound] knock: sound descriptor {:08X}", g_knockSound->GetFormID()); }
			else { logger::warn("[Sound] knock \"{}\" is not a sound descriptor in this load order; no knock sound", s); }
		}
		else { logger::info("[Sound] knock: none"); }
		ResolveSharpKnock();
		g_woodSound = dh ? dh->LookupForm<RE::BGSSoundDescriptorForm>(0x0E4CA6, "Skyrim.esm") : nullptr;
		g_doorBangIdle = dh ? dh->LookupForm<RE::TESIdleForm>(0x0ABEF2, "Skyrim.esm") : nullptr;
		logger::info("[Sound] wood knock: sound FSTPlayerWoodBarefootSprintL {}, idle IdleMT_DoorBang {}", g_woodSound ? "found" : "MISSING", g_doorBangIdle ? "found" : "MISSING");
		g_wood.reset();
		g_answer.reset();

		// The get-out nag topics: every Time To Go, Trespass and Trespass Against NPC topic in the load order.
		UnmuteNags("settings read");
		g_nagTopics.clear();
		if (dh)
		{
			for (auto* t : dh->GetFormArray<RE::TESTopic>())
			{
				const auto sub = t ? t->data.subtype.get() : RE::DIALOGUE_DATA::Subtype::kCustom;
				if (sub == RE::DIALOGUE_DATA::Subtype::kTimeToGo || sub == RE::DIALOGUE_DATA::Subtype::kTrespass || sub == RE::DIALOGUE_DATA::Subtype::kTrespassAgainstNPC)
				{
					g_nagTopics.push_back(t);
				}
			}
		}
		if (auto* blocking = dh ? dh->LookupForm<RE::TESTopic>(kTrespassBlockingTopic, "Skyrim.esm") : nullptr;
			blocking && std::find(g_nagTopics.begin(), g_nagTopics.end(), blocking) == g_nagTopics.end())
		{
			g_nagTopics.push_back(blocking);
		}
		logger::info("get-out nag topics (Time To Go, Trespass, Trespass Against NPC, the trespassing blocking topic): {}", g_nagTopics.size());
		MuteNags(nullptr);   // a let-in already holding (settings reloaded mid-let-in)

		// The speech-check lines, Skyrim.esm only.
		RestoreNarrowed();
		for (std::size_t s = 0; s < kSpeechLines.size(); ++s)
		{
			g_speech[s].clear();
			for (const auto& line : kSpeechLines[s])
			{
				if (!line.topic) { continue; }
				auto* t = dh ? dh->LookupForm<RE::TESTopic>(line.topic, "Skyrim.esm") : nullptr;
				auto* i = dh ? dh->LookupForm<RE::TESTopicInfo>(line.info, "Skyrim.esm") : nullptr;
				bool inTopic = false;
				for (std::uint32_t n = 0; t && t->topicInfos && n < t->numTopicInfos; ++n) { inTopic = inTopic || t->topicInfos[n] == i; }
				if (t && i && inTopic) { g_speech[s].push_back({ t, i, &line }); }
				else { logger::warn("[Voice] speech-check line {:06X}/{:06X} is not in this Skyrim.esm; left out", line.topic, line.info); }
			}
		}
		logger::info("[Voice] speech-check lines: persuaded {}, not persuaded {}, intimidated {}, not intimidated {}", g_speech[0].size(), g_speech[1].size(), g_speech[2].size(), g_speech[3].size());
	}

	void OnGameLoaded()
	{
		g_doorName = {};  // a save never holds the name (BeforeSave), so the loaded door has its own
		RestoreNarrowed();
		g_tableBuilt = false;
		g_promptDoor = 0;
		g_choiceDoor = 0;
		g_buttons.clear();
		g_passDoor = 0;
		g_passLeft = 0.0F;
		g_choiceRunDoor = 0;
		g_voiceVolume = {};
		g_refusal = {};
		g_over = {};
	}

	void RefreshPrompt()
	{
		g_promptDoor = 0;
		Dirty();
	}

	void OnSave(SKSE::SerializationInterface* a_intfc)
	{
		if (!a_intfc || !g_letIn.door) { return; }
		if (a_intfc->OpenRecord(kCoSaveRecord, kCoSaveVersion))
		{
			a_intfc->WriteRecordData(g_letIn);
		}
	}

	void OnLoad(SKSE::SerializationInterface* a_intfc)
	{
		if (!a_intfc) { return; }
		std::uint32_t type, version, length;
		while (a_intfc->GetNextRecordInfo(type, version, length))
		{
			if (type != kCoSaveRecord) { continue; }
			LetIn saved;
			bool read = false;
			if (version == kCoSaveVersion && length == sizeof(LetIn))
			{
				read = a_intfc->ReadRecordData(saved) == sizeof(LetIn);
			}
			else if (version == 1 && length == sizeof(LetInV1))
			{
				// 1.3.1 and earlier: Knock always unlocked the door; the level is taken from the door once it is resolved.
				LetInV1 old;
				read = a_intfc->ReadRecordData(old) == sizeof(LetInV1);
				saved.door = old.door;
				saved.cell = old.cell;
				saved.cellWasPublic = old.cellWasPublic;
				saved.weUnlocked = true;
				saved.lockLevel = -1;   // filled in below
			}
			else
			{
				logger::warn("co-save: let-in record version {} length {} not understood; skipped", version, length);
				continue;
			}
			if (read && a_intfc->ResolveFormID(saved.door, saved.door) && a_intfc->ResolveFormID(saved.cell, saved.cell))
			{
				if (version == 1)
				{
					auto* door = RE::TESForm::LookupByID<RE::TESObjectREFR>(saved.door);
					auto* lock = door ? door->GetLock() : nullptr;
					saved.lockLevel = lock ? lock->baseLevel : 0;
				}
				g_letIn = saved;
				ApplyLetIn(false);
				MuteNags(nullptr);
				logger::info("the save holds a let-in (record version {}): door {:08X}, cell {:08X}, Knock unlocked it: {}, lock level {}", version, g_letIn.door, g_letIn.cell,
					g_letIn.weUnlocked, static_cast<int>(g_letIn.lockLevel));
			}
			else { logger::warn("co-save: let-in record could not be read or its forms resolved; no let-in restored"); }
		}
	}

	void OnRevert(SKSE::SerializationInterface*)
	{
		EndLetIn("another game is loading");
		OnGameLoaded();
	}

	std::string StateJson()
	{
		auto* calendar = RE::Calendar::GetSingleton();
		std::string events;
		for (const auto& e : g_events) { events += (events.empty() ? "\"" : ",\"") + Escape(e) + "\""; }
		const auto opt = [](const auto& a_v) { return a_v ? std::to_string(static_cast<int>(*a_v)) : std::string("null"); };
		const std::string overrides = std::format("{{\"speech\":{},\"rank\":{},\"playerLevel\":{},\"theirLevel\":{},\"confidence\":{},\"bounty\":{},\"stolen\":{},\"night\":{},\"asleep\":{}}}",
			opt(g_over.speech), opt(g_over.rank), opt(g_over.playerLevel), opt(g_over.theirLevel), opt(g_over.confidence), opt(g_over.bounty), opt(g_over.stolen), opt(g_over.night), opt(g_over.asleep));
		const std::string decision = std::format("{{\"friendRank\":{},\"knockSpeech\":{},\"persuadeSpeech\":{},\"nightPenalty\":{},\"asleepPenalty\":{},\"bountyGold\":{},\"bountyPenalty\":{},"
			"\"thiefGold\":{},\"thiefPenalty\":{},\"dislikePenalty\":{},\"intimidateMargin\":{},\"retryHours\":{}}}",
			settings::friendRank, settings::knockSpeech, settings::persuadeSpeech, settings::nightPenalty, settings::asleepPenalty, settings::bountyGold, settings::bountyPenalty,
			settings::thiefGold, settings::thiefPenalty, settings::dislikePenalty, settings::intimidateMargin, settings::retryHours);
		return std::format(
			"{{\"ok\":true,\"enabled\":{},\"dayStart\":{},\"dayEnd\":{},\"hour\":{:.2f},\"isDay\":{},\"simpleActivate\":{},\"promptDoor\":\"{:08X}\",\"choiceDoor\":\"{:08X}\",\"buttons\":{},"
			"\"letIn\":{{\"door\":\"{:08X}\",\"cell\":\"{:08X}\",\"cellWasPublic\":{},\"weUnlocked\":{},\"lockLevel\":{}}},\"publicCells\":{{\"built\":{},\"count\":{}}},\"pluginLocks\":{{\"built\":{},\"doors\":{},\"locked\":{}}},"
			"\"refusal\":{{\"door\":\"{:08X}\",\"speaker\":\"{:08X}\",\"active\":{},\"triedPersuade\":{},\"triedIntimidate\":{}}},"
			"\"topics\":{{\"letIn\":\"{:08X}\",\"refuse\":\"{:08X}\"}},\"settings\":{},\"overrides\":{},\"lastDecision\":{},"
			"\"table\":{{\"built\":{},\"actors\":{},\"ms\":{}}},"
			"\"exclusions\":{{\"forms\":{},\"editorIDs\":{},\"unresolved\":{}}},"
			"\"counts\":{{\"prompts\":{},\"knocks\":{},\"letIn\":{},\"nobody\":{},\"refused\":{},\"persuaded\":{},\"notPersuaded\":{},\"intimidated\":{},\"notIntimidated\":{},\"says\":{},\"sayFailed\":{},\"trespassBlocked\":{},\"nagMutes\":{},\"nagLeaks\":{},\"nagsMutedNow\":{},\"trespassFlagCleared\":{},\"knockSounds\":{},\"voiceVolumeSet\":{},\"voiceVolumeMissed\":{},\"perkChoiceRuns\":{},\"perkDefaultKnock\":{},\"buttonKnocks\":{}}},\"voiceVolume\":{},\"knockSound\":\"{:08X}\",\"events\":[{}]}}",
			settings::enabled, settings::dayStartHour, settings::dayEndHour, calendar ? calendar->GetHour() : -1.0F, IsDay(), g_simpleActivate, g_promptDoor, g_choiceDoor, g_buttons.size(),
			g_letIn.door, g_letIn.cell, g_letIn.cellWasPublic, g_letIn.weUnlocked, static_cast<int>(g_letIn.lockLevel), g_publicCellsBuilt, g_publicCells.size(), g_pluginLocksBuilt, g_pluginDoors.size(), g_pluginLocks.size(),
			g_refusal.door, g_refusal.speaker, RefusalActive(g_refusal.door), g_refusal.triedPersuade, g_refusal.triedIntimidate,
			g_letInTopic ? g_letInTopic->GetFormID() : 0, g_refuseTopic ? g_refuseTopic->GetFormID() : 0, decision, overrides, g_lastDecision,
			g_tableBuilt, g_tableActors, g_tableMs,
			g_excludedIDs.size(), g_excludedEditorIDs.size(), g_excludedUnresolved,
			g_promptsShown, g_knocks, g_letIns, g_nobody, g_refused, g_persuaded, g_notPersuaded, g_intimidated, g_notIntimidated, g_says, g_sayFailed, g_trespassBlocked, g_nagMutes, g_nagLeaks, !g_muted.empty(), g_trespassFlagCleared,
			g_knockSounds, g_voiceVolumeSet, g_voiceVolumeMissed, g_perkChoiceRuns, g_perkDefaultKnock, g_buttonKnocks, settings::voiceVolume, g_knockSound ? g_knockSound->GetFormID() : 0, events);
	}

	void BeforeSave()
	{
		// Off for the save only; the watch goes on, and the next frame names the door again while its subtitle is up.
		if (g_doorName.door) { Unname(RE::TESForm::LookupByID<RE::TESObjectREFR>(g_doorName.door), "before a save"); }
	}

	std::string SubtitlesJson()
	{
		std::string list;
		auto* manager = RE::SubtitleManager::GetSingleton();
		if (manager)
		{
			RE::BSSpinLockGuard guard(manager->lock);
			for (auto& entry : manager->subtitles)
			{
				auto ref = entry.speaker.get();
				if (!list.empty()) { list += ","; }
				list += std::format("{{\"speaker\":\"{:08X}\",\"name\":\"{}\",\"text\":\"{}\"}}", ref ? ref->GetFormID() : 0,
					ref ? Escape(ref->GetDisplayFullName()) : "", Escape(entry.subtitle.c_str()));
			}
		}
		return std::format("{{\"ok\":{},\"op\":\"subtitles\",\"subtitles\":[{}],\"doorNamed\":\"{:08X}\",\"named\":{},\"restored\":{}}}",
			manager != nullptr, list, g_doorName.door, g_doorNamed, g_doorNameRestored);
	}

	std::string CheckJson(std::uint32_t a_refID)
	{
		auto* door = RE::TESForm::LookupByID<RE::TESObjectREFR>(a_refID);
		if (!door) { return std::format("{{\"ok\":false,\"error\":\"no reference {:08X}\"}}", a_refID); }
		g_tableBuilt = false;
		Home home;
		const auto verdict = Classify(door, home);
		std::string residents;
		for (auto* actor : home.residents)
		{
			residents += std::format("{}{{\"id\":\"{:08X}\",\"name\":\"{}\",\"rank\":{},\"child\":{},\"asleep\":{},\"loaded\":{},\"lineLetIn\":{},\"lineRefuse\":{}}}", residents.empty() ? "" : ",", actor->GetFormID(), Escape(actor->GetDisplayFullName()),
				RankOf(actor->GetActorBase()), actor->IsChild(), IsAsleep(actor), actor->Is3DLoaded(), HasLineFor(g_letInTopic, actor), HasLineFor(g_refuseTopic, actor));
		}
		// Who the owner's and the cell's people are by name, and where the game holds them: the proof of what an unloaded cell shows.
		std::string people;
		for (const auto id : g_actors)
		{
			auto* actor = RE::TESForm::LookupByID<RE::Actor>(id);
			if (!actor || !home.cell) { continue; }
			const bool ownersNPC = home.ownerNPC && actor->GetActorBase() == home.ownerNPC;
			const bool member = home.ownerFaction && actor->IsInFaction(home.ownerFaction);
			if (!ownersNPC && !member) { continue; }
			const auto* parent = actor->GetParentCell();
			const auto* save = actor->GetSaveParentCell();
			people += std::format("{}{{\"id\":\"{:08X}\",\"name\":\"{}\",\"parent\":\"{:08X}\",\"save\":\"{:08X}\",\"process\":{},\"dead\":{},\"disabled\":{}}}", people.empty() ? "" : ",",
				id, Escape(actor->GetDisplayFullName()), parent ? parent->GetFormID() : 0, save ? save->GetFormID() : 0, actor->GetActorRuntimeData().currentProcess != nullptr, actor->IsDead(), actor->IsDisabled());
		}
		std::string decision = "null";
		if (verdict == Verdict::kHome)
		{
			const auto in = Gather(home);
			if (in.speaker) { decision = DecisionJson("check", in, Judge(in)); }
		}
		return std::format(
			"{{\"ok\":true,\"verdict\":\"{}\",\"publicWhy\":\"{}\",\"foundBy\":\"{}\",\"decision\":{},\"refusalActive\":{},\"cell\":\"{:08X}\",\"cellAttached\":{},\"owner\":\"{:08X}\",\"ownerType\":\"{}\",\"residents\":[{}],\"ownerPeople\":[{}]}}",
			Name(verdict), home.publicWhy ? home.publicWhy : "", home.method, decision, RefusalActive(a_refID), home.cell ? home.cell->GetFormID() : 0, home.cell ? home.cell->IsAttached() : false, home.owner ? home.owner->GetFormID() : 0,
			home.ownerNPC ? "npc" : (home.ownerFaction ? "faction" : (home.owner ? "other" : "none")), residents, people);
	}

	std::string ActJson(std::uint32_t a_refID, const char* a_act)
	{
		auto* door = RE::TESForm::LookupByID<RE::TESObjectREFR>(a_refID);
		if (!door) { return std::format("{{\"ok\":false,\"error\":\"no reference {:08X}\"}}", a_refID); }
		const std::string_view act = a_act ? a_act : "";
		const Act which = act == "persuade" ? Act::kPersuade : (act == "intimidate" ? Act::kIntimidate : Act::kKnock);
		g_tableBuilt = false;
		Home home;
		const auto verdict = Classify(door, home);
		if (verdict != Verdict::kHome) { return std::format("{{\"ok\":false,\"verdict\":\"{}\"}}", Name(verdict)); }
		Attempt(door, home, which);
		return std::format("{{\"ok\":true,\"op\":\"{}\",\"decision\":{},\"state\":{}}}", ActName(which), g_lastDecision, StateJson());
	}

	std::string ChoiceJson(std::uint32_t a_refID, bool a_refusalBox)
	{
		auto* door = RE::TESForm::LookupByID<RE::TESObjectREFR>(a_refID);
		if (!door) { return std::format("{{\"ok\":false,\"error\":\"no reference {:08X}\"}}", a_refID); }
		Home home;
		const auto verdict = Classify(door, home);
		if (verdict != Verdict::kHome) { return std::format("{{\"ok\":false,\"verdict\":\"{}\"}}", Name(verdict)); }
		const bool refusal = a_refusalBox || RefusalActive(a_refID);
		if (refusal && !g_refusal.door) { return R"({"ok":false,"error":"no refusal to answer; knock first"})"; }
		const bool shown = refusal ? ShowRefusalBox(door, home) : ShowChoice(door, home);
		return std::format("{{\"ok\":{},\"box\":\"{}\",\"buttons\":{}}}", shown, refusal ? "refusal" : "knock", g_buttons.size());
	}

	std::string SetJson(const std::function<std::optional<int>(const char*)>& a_field, bool a_clear)
	{
		if (a_clear) { g_over = {}; }
		else
		{
			if (auto v = a_field("speech")) { g_over.speech = v; }
			if (auto v = a_field("rank")) { g_over.rank = v; }
			if (auto v = a_field("playerLevel")) { g_over.playerLevel = v; }
			if (auto v = a_field("theirLevel")) { g_over.theirLevel = v; }
			if (auto v = a_field("confidence")) { g_over.confidence = v; }
			if (auto v = a_field("bounty")) { g_over.bounty = v; }
			if (auto v = a_field("stolen")) { g_over.stolen = v; }
			if (auto v = a_field("night")) { g_over.night = *v != 0; }
			if (auto v = a_field("asleep")) { g_over.asleep = *v != 0; }
			if (auto v = a_field("resetRefusal"); v && *v) { g_refusal = {}; }
		}
		logger::info("DevBench {} the decision overrides", a_clear ? "cleared" : "set");
		return StateJson();
	}

	std::string EndLetInJson()
	{
		EndLetIn("DevBench");
		return R"({"ok":true,"op":"endletin"})";
	}
}
