// Written by tools/voice/pack.py from tools/voice/talk.py: what an eraser can say in a conversation. A sentence is a move and an
// argument; its recordings are filed under BASE[move] + argument.
#pragma once
#include <cstdint>

enum class Move : uint8_t {
    Hail, HailBack, AskName, MyName, AskState, AndYou, State, Care, Scorn, AskPast, When, Past,
    News, React, AskSource, Source, AskWhere, Where, DontKnow, WontTell, AskGo, Going, Propose, Urge,
    Agree, Counter, Doing, AskDoing, Decline, LetItBe, AskItem, Give, Deny, Trade, Lack, Deal,
    NoDeal, Warn, Heed, Scoff, Accuse, Admit, DenyIt, Blame, Excuse, Forgive, NoForgive, Promise,
    Remind, PaidBack, NotYet, AskView, View, Same, Differ, Tease, Retort, LaughOff, Praise, Flattered,
    Thanks, Welcome, Bye, ByeBack, BreakOff, NoTalk, Aizuchi, Tale, PastAt, AskFelt, PastFelt, AskThen,
    PastEnd, Lesson, Taught, SameHere, Theirs, Box, BoxBack, Order, Ack, Rally, Turf, Ill,
    Wind, Free, Rag, Pain, Dread, ReelOpen, ReelAt, ReelWhen, Reel, ReelThink, ReelTurn, ReelEnd,
    Count
};
namespace says {
inline constexpr uint16_t BASE[] = {0, 5, 10, 11, 12, 20, 21, 39, 57, 75, 78, 82, 147, 167, 267, 268, 271, 278, 322, 325, 327, 328, 349, 367, 385, 403, 421, 439, 440, 452, 453, 463, 473, 483, 493, 503, 504, 505, 520, 535, 550, 559, 568, 577, 586, 595, 596, 597, 601, 605, 606, 607, 621, 663, 664, 665, 674, 683, 684, 691, 698, 703, 704, 708, 709, 714, 719, 723, 1747, 1769, 1770, 1778, 1779, 1791, 1803, 1804, 1807, 1849, 1867, 1885, 1895, 1905, 1929, 1938, 1949, 1963, 1969, 1974, 1986, 1993, 2001, 2009, 2014, 2042, 2052, 2059};
inline constexpr uint16_t ARGS[] = {5, 5, 1, 1, 8, 1, 18, 18, 18, 3, 4, 65, 20, 100, 1, 3, 7, 44, 3, 2, 1, 21, 18, 18, 18, 18, 18, 1, 12, 1, 10, 10, 10, 10, 10, 1, 1, 15, 15, 15, 9, 9, 9, 9, 9, 1, 1, 4, 4, 1, 1, 14, 42, 1, 1, 9, 9, 1, 7, 7, 5, 1, 4, 1, 5, 5, 4, 1024, 22, 1, 8, 1, 12, 12, 1, 3, 42, 18, 18, 10, 10, 24, 9, 11, 14, 6, 5, 12, 7, 8, 8, 5, 28, 10, 7, 8};
inline constexpr int MEANINGS = 2067, TALES = 128;
inline constexpr uint8_t TALE_LINES[] = {5, 5, 5, 5, 5, 6, 5, 6, 6, 5, 6, 5, 6, 5, 6, 6, 5, 5, 5, 6, 5, 5, 5, 6, 6, 6, 6, 5, 5, 5, 5, 5, 6, 5, 5, 5, 4, 4, 5, 6, 5, 6, 6, 6, 5, 5, 4, 6, 5, 5, 5, 5, 5, 5, 5, 6, 5, 6, 4, 5, 6, 5, 4, 5, 5, 6, 4, 6, 5, 5, 5, 5, 6, 5, 5, 5, 6, 6, 5, 6, 5, 6, 6, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 5, 6, 6, 6, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 5, 6, 6, 6, 7};
inline constexpr uint8_t TALE_SETTING[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 4, 4, 4, 4, 4, 4, 4, 8, 8, 8, 8, 8, 8, 16, 16, 16, 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
inline constexpr const char* NAMES[] = {"Hail", "HailBack", "AskName", "MyName", "AskState", "AndYou", "State", "Care", "Scorn", "AskPast", "When", "Past", "News", "React", "AskSource", "Source", "AskWhere", "Where", "DontKnow", "WontTell", "AskGo", "Going", "Propose", "Urge", "Agree", "Counter", "Doing", "AskDoing", "Decline", "LetItBe", "AskItem", "Give", "Deny", "Trade", "Lack", "Deal", "NoDeal", "Warn", "Heed", "Scoff", "Accuse", "Admit", "DenyIt", "Blame", "Excuse", "Forgive", "NoForgive", "Promise", "Remind", "PaidBack", "NotYet", "AskView", "View", "Same", "Differ", "Tease", "Retort", "LaughOff", "Praise", "Flattered", "Thanks", "Welcome", "Bye", "ByeBack", "BreakOff", "NoTalk", "Aizuchi", "Tale", "PastAt", "AskFelt", "PastFelt", "AskThen", "PastEnd", "Lesson", "Taught", "SameHere", "Theirs", "Box", "BoxBack", "Order", "Ack", "Rally", "Turf", "Ill", "Wind", "Free", "Rag", "Pain", "Dread", "ReelOpen", "ReelAt", "ReelWhen", "Reel", "ReelThink", "ReelTurn", "ReelEnd"};
namespace Hail { enum : int { Stranger, Mate, Friend, Family, Foe }; }
namespace HailBack = Hail;
namespace AskState { enum : int { General, Wound, Crying, Angry, Shaking, Naked, Alone, Sick }; }
namespace State { enum : int { Fine, Great, Pain, Bleeding, Hungry, Sleepy, Scared, Lonely, Bored, Angry, Sad, Grief, Sick, Ashamed, Tired, Old, High, Private }; }
namespace Care = State;
namespace Scorn = State;
namespace AskPast { enum : int { What, Who, When }; }
namespace When { enum : int { Now, Today, Before, Old }; }
namespace Past { enum : int { HitThem, HitHuman, HitUnknown, RobbedThem, RobbedHuman, RobbedUnknown, StrippedThem, StrippedHuman, StrippedUnknown, CutThem, CutHuman, CutUnknown, TornThem, TornHuman, TornUnknown, ThrownThem, ThrownHuman, ThrownUnknown, PinnedThem, PinnedHuman, PinnedUnknown, ShotThem, ShotHuman, ShotUnknown, StabbedThem, StabbedHuman, StabbedUnknown, PushedThem, PushedHuman, PushedUnknown, BurgledThem, BurgledHuman, BurgledUnknown, BlindedThem, BlindedHuman, BlindedUnknown, BetrayedThem, BetrayedHuman, BetrayedUnknown, MockedThem, MockedHuman, MockedUnknown, FedThem, FedHuman, FedUnknown, StrokedThem, StrokedHuman, StrokedUnknown, TreatedThem, TreatedHuman, TreatedUnknown, ClothedThem, ClothedHuman, ClothedUnknown, SavedThem, SavedHuman, SavedUnknown, LostFriend, SawDeath, Pecked, Rejected, Fell, Won, Fled, Nothing }; }
namespace News { enum : int { Thief, Brute, Cruel, Killer, Traitor, Armed, Kind, Leader, Rich, Boxer, Room, Favoured, Couple, Weak, Hurt, Gone, Shame, Sick, Dying, Mad }; }
namespace React { enum : int { ThiefShock, ThiefSide, ThiefAgainst, ThiefDoubt, ThiefCold, BruteShock, BruteSide, BruteAgainst, BruteDoubt, BruteCold, CruelShock, CruelSide, CruelAgainst, CruelDoubt, CruelCold, KillerShock, KillerSide, KillerAgainst, KillerDoubt, KillerCold, TraitorShock, TraitorSide, TraitorAgainst, TraitorDoubt, TraitorCold, ArmedShock, ArmedSide, ArmedAgainst, ArmedDoubt, ArmedCold, KindShock, KindSide, KindAgainst, KindDoubt, KindCold, LeaderShock, LeaderSide, LeaderAgainst, LeaderDoubt, LeaderCold, RichShock, RichSide, RichAgainst, RichDoubt, RichCold, BoxerShock, BoxerSide, BoxerAgainst, BoxerDoubt, BoxerCold, RoomShock, RoomSide, RoomAgainst, RoomDoubt, RoomCold, FavouredShock, FavouredSide, FavouredAgainst, FavouredDoubt, FavouredCold, CoupleShock, CoupleSide, CoupleAgainst, CoupleDoubt, CoupleCold, WeakShock, WeakSide, WeakAgainst, WeakDoubt, WeakCold, HurtShock, HurtSide, HurtAgainst, HurtDoubt, HurtCold, GoneShock, GoneSide, GoneAgainst, GoneDoubt, GoneCold, ShameShock, ShameSide, ShameAgainst, ShameDoubt, ShameCold, SickShock, SickSide, SickAgainst, SickDoubt, SickCold, DyingShock, DyingSide, DyingAgainst, DyingDoubt, DyingCold, MadShock, MadSide, MadAgainst, MadDoubt, MadCold }; }
namespace Source { enum : int { Saw, Heard, Vague }; }
namespace AskWhere { enum : int { Them, Food, Toy, Blade, Sleeve, Exit, Friend }; }
namespace Where { enum : int { HereLives, HereLies, ThereLives, ThereLies, UpLives, UpLies, DownLives, DownLies, LadderLives, LadderLies, RoomLives, RoomLies, DoorLives, DoorLies, CornerLives, CornerLies, FeederLives, FeederLies, GlassLives, GlassLies, TurfLives, TurfLies, DrainLives, DrainLies, LiftLives, LiftLies, PressLives, PressLies, WallLives, WallLies, HoleLives, HoleLies, BeltLives, BeltLies, TableLives, TableLies, BoxLives, BoxLies, DeskLives, DeskLies, BloodLives, BloodLies, DeadLives, DeadLies }; }
namespace DontKnow { enum : int { Where, Who, What }; }
namespace WontTell { enum : int { Ask, Afraid }; }
namespace Going { enum : int { There, Up, Down, Ladder, Room, Door, Corner, Feeder, Glass, Turf, Drain, Lift, Press, Wall, Hole, Belt, Table, Box, Desk, Blood, Dead }; }
namespace Propose { enum : int { Stroll, Explore, Climb, Eat, Nap, Play, Hide, Escape, Attack, Rob, Rescue, Board, Beg, Share, Guard, Gang, Door, Dress }; }
namespace Urge = Propose;
namespace Agree = Propose;
namespace Counter = Propose;
namespace Doing = Propose;
namespace Decline { enum : int { Tired, Scared, Hurts, Busy, Dislike, Dull, Distrust, Hopeless, Forbidden, Sad, Wrong, Alone }; }
namespace AskItem { enum : int { White, Black, Ball, Block, Needle, Blade, Rag, Putty, Lead, Place }; }
namespace Give = AskItem;
namespace Deny = AskItem;
namespace Trade = AskItem;
namespace Lack = AskItem;
namespace Warn { enum : int { Hand, Scissors, Press, Hole, Fly, Rot, Drain, Gun, Vacuum, Dark, Board, Knife, Brute, Thief, Armed }; }
namespace Heed = Warn;
namespace Scoff = Warn;
namespace Accuse { enum : int { Stole, Hit, Lied, Told, Tore, Pushed, Room, Owes, Friend }; }
namespace Admit = Accuse;
namespace DenyIt = Accuse;
namespace Blame = Accuse;
namespace Excuse = Accuse;
namespace Promise { enum : int { Pay, Help, Secret, Stay }; }
namespace Remind = Promise;
namespace AskView { enum : int { Human, Ship, Box, Pit, Scissors, Cage, Food, Fly, Future, Death, Dirt, Boss, Night, Life }; }
namespace View { enum : int { HumanGood, HumanBad, HumanPlain, ShipGood, ShipBad, ShipPlain, BoxGood, BoxBad, BoxPlain, PitGood, PitBad, PitPlain, ScissorsGood, ScissorsBad, ScissorsPlain, CageGood, CageBad, CagePlain, FoodGood, FoodBad, FoodPlain, FlyGood, FlyBad, FlyPlain, FutureGood, FutureBad, FuturePlain, DeathGood, DeathBad, DeathPlain, DirtGood, DirtBad, DirtPlain, BossGood, BossBad, BossPlain, NightGood, NightBad, NightPlain, LifeGood, LifeBad, LifePlain }; }
namespace Tease { enum : int { Naked, Armless, Short, Dark, Rag, Feeble, Crybaby, Aged, Filthy }; }
namespace Retort = Tease;
namespace Praise { enum : int { Strong, Kind, Clean, Brave, Cloth, Smart, Quick }; }
namespace Flattered = Praise;
namespace Thanks { enum : int { Info, Item, Care, Rescue, Company }; }
namespace Bye { enum : int { Mate, Friend, Cold, Sad }; }
namespace BreakOff { enum : int { Hand, Hurt, Fight, Panic, Need }; }
namespace NoTalk { enum : int { Angry, Sad, Scared, Busy, Hate }; }
namespace Aizuchi { enum : int { Listen, Wow, Sorrow, Yes }; }
namespace PastAt { enum : int { Here, There, Up, Down, Ladder, Room, Door, Corner, Feeder, Glass, Turf, Drain, Lift, Press, Wall, Hole, Belt, Table, Box, Desk, Blood, Dead }; }
namespace PastFelt { enum : int { Scared, Hurt, Angry, Sad, Happy, Ashamed, Numb, Warm }; }
namespace PastEnd { enum : int { Healed, Scar, Lost, Forgave, Grudge, Avenged, Ran, Saved, Alone, Learnt, Proud, Ongoing }; }
namespace Lesson { enum : int { Hand, Scissors, Press, Knife, Fly, Dark, Others, Fight, Food, Blood, Heights, Gun }; }
namespace SameHere { enum : int { Me, Saw, Heard }; }
namespace Theirs { enum : int { HitSeen, HitTold, RobbedSeen, RobbedTold, StrippedSeen, StrippedTold, CutSeen, CutTold, TornSeen, TornTold, ThrownSeen, ThrownTold, ShotSeen, ShotTold, StabbedSeen, StabbedTold, PushedSeen, PushedTold, RescuedSeen, RescuedTold, FedSeen, FedTold, PettedSeen, PettedTold, DiedSeen, DiedTold, BoxedSeen, BoxedTold, LeftSeen, LeftTold, FellSeen, FellTold, WonSeen, WonTold, FledSeen, FledTold, IllSeen, IllTold, HealedSeen, HealedTold, CrushedSeen, CrushedTold }; }
namespace Box { enum : int { WhereTo, Tight, Dark, Excited, Lean, Song, Count, Worry, Swap, Hands, Farewell, Hush, Thanks, Dream, Story, Shake, Friend, Quarrel }; }
namespace BoxBack = Box;
namespace Order { enum : int { Press, Cloth, Carry, Watch, Call, Shield, Distract, Back, Hand, Food }; }
namespace Ack = Order;
namespace Rally { enum : int { HerdCall, HerdRest, HerdYes, FamilyMeal, FamilyNight, FamilyScold, FamilyLove, FaithPreach, FaithPray, FaithYes, YankeeBoast, YankeeThreat, YankeeOath, YankeeYes, Elect, Accept, Challenge, Yield, Invite, Join, Refuse, Expel, Guard, Honour }; }
namespace Turf { enum : int { Mine, ComeIn, BackOff, Leaving, Retake, Mark, Nice, Gift, Lost }; }
namespace Ill { enum : int { Cough, Fever, Away, Cover, Apart, Clean, Dirty, Better, Worse, Many, Nurse }; }
namespace Wind { enum : int { Oops, Laugh, Stink, Proud, Deny, Who, Hold, Need, Relief, Accident, See, DontLook, Kind, Scare }; }
namespace Free { enum : int { LetGo, HoldOn, TakeMe, Please, Lost, Back }; }
namespace Rag { enum : int { Take, Bind, Wear, Strip, Pardon }; }
namespace Pain { enum : int { Nick, Sore, Sharp, Crush, Tear, Choke, Moan, Fade, Head, Eye, Belly, Arm }; }
namespace Dread { enum : int { Uneasy, Frozen, Rising, Break, Beg, After, Laugh }; }
namespace ReelOpen { enum : int { First, Sudden, Regret, Thanks, Alone, Friend, Old, Hand }; }
namespace ReelAt { enum : int { Belt, Table, Box, Pit, Cage, Desk, Straw, Shop }; }
namespace ReelWhen { enum : int { Birth, Young, Middle, Late, Last }; }
namespace Reel { enum : int { FirstAlone, FirstFriend, FirstFoe, FirstHand, GladAlone, GladFriend, GladFoe, GladHand, AfraidAlone, AfraidFriend, AfraidFoe, AfraidHand, SadAlone, SadFriend, SadFoe, SadHand, FuriousAlone, FuriousFriend, FuriousFoe, FuriousHand, AshamedAlone, AshamedFriend, AshamedFoe, AshamedHand, HurtAlone, HurtFriend, HurtFoe, HurtHand }; }
namespace ReelThink { enum : int { Forgive, Regret, Thankful, Proud, Laugh, Longing, Bitter, Wonder, Accept, Love }; }
namespace ReelTurn { enum : int { Next, But, Back, Same, Person, Light, Slow }; }
namespace ReelEnd { enum : int { Peace, Fear, Friend, Hand, Alone, Promise, Dream, Joke }; }
}  // namespace says
