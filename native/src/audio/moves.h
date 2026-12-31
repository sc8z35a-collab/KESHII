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
    HuCall, HuWhy, HuWish, Link, Who, At, Tide, Told, Echo, So, Grasp, Intro,
    IntroAsk, IntroBack, Swap, Secret, SecretBack, Invite, InviteBack, Mourn, MournBack, Odd, OddBack, Quar,
    QuarBack, Lead, Follow, Alarm, Stand, Prey, OfHuman, OfHumanBack, Army, ArmyBack, Save, SaveBack,
    Ways, WaysBack, Pet,
    Count
};
namespace says {
inline constexpr uint16_t BASE[] = {0, 5, 10, 11, 12, 20, 21, 39, 57, 75, 78, 82, 147, 167, 267, 268, 271, 278, 322, 325, 327, 328, 349, 367, 385, 403, 421, 439, 440, 452, 456, 466, 476, 486, 496, 506, 507, 508, 523, 538, 553, 562, 571, 580, 589, 598, 599, 600, 604, 608, 609, 610, 624, 666, 667, 668, 677, 686, 687, 694, 701, 708, 709, 713, 714, 719, 724, 733, 1757, 1779, 1780, 1788, 1789, 1801, 1813, 1814, 1817, 1859, 1877, 1895, 1905, 1915, 1939, 1948, 1959, 1973, 1979, 1984, 1996, 2003, 2011, 2019, 2024, 2052, 2062, 2069, 2077, 2085, 2140, 2156, 2178, 2184, 2226, 2345, 2464, 2583, 2630, 2655, 2688, 2696, 2706, 2724, 2736, 2749, 2764, 2783, 2799, 2817, 2844, 2865, 2879, 2896, 2921, 2937, 2959, 2979, 2989, 3017, 3032, 3062, 3075, 3092, 3102, 3124, 3136};
inline constexpr uint16_t ARGS[] = {5, 5, 1, 1, 8, 1, 18, 18, 18, 3, 4, 65, 20, 100, 1, 3, 7, 44, 3, 2, 1, 21, 18, 18, 18, 18, 18, 1, 12, 4, 10, 10, 10, 10, 10, 1, 1, 15, 15, 15, 9, 9, 9, 9, 9, 1, 1, 4, 4, 1, 1, 14, 42, 1, 1, 9, 9, 1, 7, 7, 7, 1, 4, 1, 5, 5, 9, 1024, 22, 1, 8, 1, 12, 12, 1, 3, 42, 18, 18, 10, 10, 24, 9, 11, 14, 6, 5, 12, 7, 8, 8, 5, 28, 10, 7, 8, 8, 55, 16, 22, 6, 42, 119, 119, 119, 47, 25, 33, 8, 10, 18, 12, 13, 15, 19, 16, 18, 27, 21, 14, 17, 25, 16, 22, 20, 10, 28, 15, 30, 13, 17, 10, 22, 12, 12};
inline constexpr int MEANINGS = 3148, TALES = 128;
inline constexpr uint8_t TALE_LINES[] = {5, 5, 5, 5, 5, 6, 5, 6, 6, 5, 6, 5, 6, 5, 6, 6, 5, 5, 5, 6, 5, 5, 5, 6, 6, 6, 6, 5, 5, 5, 5, 5, 6, 5, 5, 5, 4, 4, 5, 6, 5, 6, 6, 6, 5, 5, 4, 6, 5, 5, 5, 5, 5, 5, 5, 6, 5, 6, 4, 5, 6, 5, 4, 5, 5, 6, 4, 6, 5, 5, 5, 5, 6, 5, 5, 5, 6, 6, 5, 6, 5, 6, 6, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 5, 6, 6, 6, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 5, 6, 6, 6, 7};
inline constexpr uint8_t TALE_SETTING[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 4, 4, 4, 4, 4, 4, 4, 8, 8, 8, 8, 8, 8, 16, 16, 16, 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
inline constexpr const char* NAMES[] = {"Hail", "HailBack", "AskName", "MyName", "AskState", "AndYou", "State", "Care", "Scorn", "AskPast", "When", "Past", "News", "React", "AskSource", "Source", "AskWhere", "Where", "DontKnow", "WontTell", "AskGo", "Going", "Propose", "Urge", "Agree", "Counter", "Doing", "AskDoing", "Decline", "LetItBe", "AskItem", "Give", "Deny", "Trade", "Lack", "Deal", "NoDeal", "Warn", "Heed", "Scoff", "Accuse", "Admit", "DenyIt", "Blame", "Excuse", "Forgive", "NoForgive", "Promise", "Remind", "PaidBack", "NotYet", "AskView", "View", "Same", "Differ", "Tease", "Retort", "LaughOff", "Praise", "Flattered", "Thanks", "Welcome", "Bye", "ByeBack", "BreakOff", "NoTalk", "Aizuchi", "Tale", "PastAt", "AskFelt", "PastFelt", "AskThen", "PastEnd", "Lesson", "Taught", "SameHere", "Theirs", "Box", "BoxBack", "Order", "Ack", "Rally", "Turf", "Ill", "Wind", "Free", "Rag", "Pain", "Dread", "ReelOpen", "ReelAt", "ReelWhen", "Reel", "ReelThink", "ReelTurn", "ReelEnd", "HuCall", "HuWhy", "HuWish", "Link", "Who", "At", "Tide", "Told", "Echo", "So", "Grasp", "Intro", "IntroAsk", "IntroBack", "Swap", "Secret", "SecretBack", "Invite", "InviteBack", "Mourn", "MournBack", "Odd", "OddBack", "Quar", "QuarBack", "Lead", "Follow", "Alarm", "Stand", "Prey", "OfHuman", "OfHumanBack", "Army", "ArmyBack", "Save", "SaveBack", "Ways", "WaysBack", "Pet"};
// What moves it to speak to the human, by feeling (HuCall); the wishes that go with it are twice that number and one more.
inline constexpr uint8_t HU_FEELING[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 7, 7, 7};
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
namespace LetItBe { enum : int { Any, Leave, Later, Wait }; }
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
namespace Thanks { enum : int { Info, Item, Care, Rescue, Company, Kind, Word }; }
namespace Bye { enum : int { Mate, Friend, Cold, Sad }; }
namespace BreakOff { enum : int { Hand, Hurt, Fight, Panic, Need }; }
namespace NoTalk { enum : int { Angry, Sad, Scared, Busy, Hate }; }
namespace Aizuchi { enum : int { Listen, Wow, Sorrow, Yes, More, Nice, Name, Good, Go }; }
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
namespace HuCall { enum : int { Glad, Love, Sad, Fear, Anxious, Angry, Calm, Sorry }; }
namespace HuWhy { enum : int { Fed, Warm, Played, Cleaned, Dressed, Freed, HomeAgain, Friend, Stroked, Toy, House, Won, Years, Trusting, Saved, GentleHand, Company, Lonely, FriendGone, Starving, Freezing, Dirty, LostPart, LostDear, Blind, Ignored, Bare, HandHurts, Blades, Basin, Darkness, Beast, Plague, Witness, Tomorrow, Ship, Strain, Crowd, Noise, Aging, Torn, Stripped, FriendHurt, Stolen, Filth, Tagged, Locked, Thrown, Thinking, Weather, Question, Evening, Stole, Ran, Fought }; }
namespace HuWish { enum : int { GladMore, GladThanks, LoveStay, LoveYou, SadHold, SadHelp, FearStop, FearHide, AnxTell, AnxNear, AngryStop, AngryAnswer, CalmTalk, CalmAsk, SorryForgive, SorryPromise }; }
namespace Link { enum : int { ByTheWay, Speaking, SamePerson, SamePlace, Urgent, Lighter, Back, Resume, Where, Secret, Honest, Again, Rumour, Serious, Also, But, Because, Hard, Listen, Glad, OnlyYou, Asked }; }
namespace Who { enum : int { Self, Friend, Stranger, Somebody, Us, Many }; }
namespace At { enum : int { Favourite, Territory, Desk, Kitchen, Bed, Entrance, Floor, Memorable, Living, Bath, Balcony, Stairs, Road, Roadside, Asphalt, Grounds, Cars, Signs, Buildings, Sky, Sun, Exhaust, CityAir, FirstRoof, Glass, People, Endless, Park, Shop, Drain, Belt, Inspection, InspectionWall, Board, BoxInside, HallFloor, Server, PitWall, PitFloor, Lair, Meeting, Far }; }
namespace Tide { enum : int { CatChase, CatTook, CatSeen, SpiderChase, SpiderTook, SpiderSeen, WebStuck, RatBite, RatTook, RatSeen, AntSwarm, AntWon, AntSeen, WormSeen, WormWon, BirdTook, BirdPeck, BirdSeen, SnakeSeen, SnakeTook, BeeSting, FrogSeen, TickBite, FlyPeck, DroveOff, Repelled, CarNear, CarHit, CarSeen, DrainFall, DrainOut, Lost, FoundWay, Missing, Apart, CameHome, Sky, Sun, View, Crowd, Sign, Fumes, Lights, Grass, CrumbFound, CrumbGone, ServerFull, ServerFight, AteWell, Starved, Met, Joined, Kicked, Gathering, NewLead, Fight, Robbed, Stripped, Helped, SavedOne, Betrayed, LeftBehind, InLove, Died, FoundDead, Rite, Fever, Raving, Healed, Hurt, Drill, Raid, RaidLost, Rescued, LineStop, HFed, HCrush, HTore, HCut, HThrew, HStroke, HHeal, HTag, HLock, HClean, HWatch, HBoard, HGone, HBought, HBoxed, HKilled, HSpared, Toy, Blade, Straw, Nest, Built, Hideout, Shortcut, Danger, Fun, Fell, Escaped, Filthy, Stench, Bang, Black, Pressed, Dumped, NewOnes, Leaked, GoodDream, BadDream, Exam, HeardSecret, Haunted, Won, LostFight, Fled }; }
namespace Told = Tide;
namespace Echo = Tide;
namespace So { enum : int { Near, Careful, Run, Hide, Report, Tell, Secret, Remember, Rescue, Search, Together, Wait, Fight, Revenge, Eat, See, Again, Meet, Join, Prep, Clean, Rest, Share, Peace, Mourn, Learn, Sad, Good, Relief, Proud, Strong, Ill, Angry, Fear, Laugh, Luck, Want, Thank, Trust, Doubt, Why, Opinion, AskYou, Next, Obey, HumanGood, HumanBad }; }
namespace Grasp { enum : int { GotIt, NoWonder, ThatFace, Remember, WillTell, WontTell, WillCome, WillWatch, New, Knew, Differs, Doubt, Believe, More, When, Where, Who, Then, Safe, Same, Glad, Jealous, Praise, Hopeless, NotMine }; }
namespace Intro { enum : int { Belt, Cage, House, Road, Pit, JobWatch, JobLead, JobNurse, JobFight, JobCarry, JobNone, LikeWalk, LikeFood, LikeTalk, LikeQuiet, LikeToy, LikeCloth, LikeHuman, FearHand, FearDark, FearBeast, FearAlone, FearBlade, DreamBox, DreamFriends, DreamTravel, DreamHome, DreamPeace, DreamFight, Years, Lost, Family, Commune }; }
namespace IntroAsk { enum : int { From, Job, Like, Fear, Dream, How, Commune, Family }; }
namespace IntroBack { enum : int { Same, Interest, Respect, Pity, Laugh, Doubt, Shock, Envy, Beside, Praise }; }
namespace Swap { enum : int { Offer, AskOut, AskPeople, AskMeet, AskSafe, AskFood, Fair, Nothing, More, Enough, Doubt, Swear, Heard, Thanks, Price, Pay, Refuse, Later }; }
namespace Secret { enum : int { Can, Love, Theft, Plan, Ill, Fear, Human, Raid, Commune, Place, Dead, Lie }; }
namespace SecretBack { enum : int { Swear, Refuse, Shock, Laugh, Glad, Care, Same, Fear, With, Angry, Leak, Told, Sorry }; }
namespace Invite { enum : int { Ask, Safe, Food, Friends, Strong, Travel, Rules, Exam, Word, Welcome, Reject, WhyJoin, CanDo, Betray, Stay }; }
namespace InviteBack { enum : int { Yes, No, Think, Why, Doubt, Fear, Swear, Proud, Angry, Sad, ForFight, ForSafe, ForFriends, CanFight, CanCare, CanThink, CanCarry, Never, Leave }; }
namespace Mourn { enum : int { Shock, Gone, Why, Good, Talked, Blame, Human, Beast, Rite, Keep, Token, Empty, Live, Miss, Dream, Seat }; }
namespace MournBack { enum : int { Cry, Beside, Silent, Nobody, NotYou, Human, Revenge, Doubt, Careful, Memory, Knew, Truth, Come, LetGo, Time, With, Said, Eat }; }
namespace Odd { enum : int { Heavy, NoUse, Grey, Far, Sleepless, Blank, Nobody, Burden, Taste, Smile, Hot, Walls, Crawl, Faces, Cold, Float, King, Voices, Eyes, Yesterday, NotMe, Belt, Dead, Fly, Laugh, Small, Back }; }
namespace OddBack { enum : int { Worry, Rest, Here, Near, Leave, NotSo, Eat, Fever, Away, Look, Warm, Hold, Slow, Loud, Scary, Listen, Joke, PlayKing, Doubt, Laugh, Help }; }
namespace Quar { enum : int { Food, Turf, Toy, Insult, Decide, Lie, Near, Share, Noise, Push, Lazy, Late, Traitor, Human }; }
namespace QuarBack { enum : int { First, Proof, Half, Sorry, No, True, Why, Strong, Scared, Kind, All, Fight, Come, Enough, Fine, Leave, Grudge }; }
namespace Lead { enum : int { Follow, Way, Halt, Quiet, Run, Climb, Down, Step, Count, Rest, Near, Far, Lost, Cross, CarWait, Look, Arrived, Home, Closer, Behind, Split, Dark, Here, Wait, Hand }; }
namespace Follow { enum : int { Yes, Trust, Slow, Tired, Scared, Doubt, What, Hush, All, Missing, Glad, Help, Wow, Happy, Back, Lift }; }
namespace Alarm { enum : int { Cat, Spider, Rat, Ant, Worm, Bird, Snake, Bee, Car, Water, Caught, Dying, Missing, Raid, Fell, All, Gather, Hide, Help, Behind, Safe, Gone }; }
namespace Stand { enum : int { Together, Eyes, Legs, Hold, Pull, LetGo, Shield, TooStrong, Retreat, NoSave, NotNeeded, CutOff, Forgive, DontLeave, Traitor, Won, Eat, Power, Bellyache, Mine }; }
namespace Prey { enum : int { Drag, Lair, Young, Alive, Call, Tell, Bite, Loose, Cold, Sorry }; }
namespace OfHuman { enum : int { Kind, Cruel, Moody, Feeds, Heals, Kills, Watches, Board, Tags, Huge, Warm, Hears, Lonely, WhyKeep, Locks, Cleans, Filth, Trick, Need, Steps, Heart, Kept, Broke, Saved, Belt, Sleeps, Weak, Gifts }; }
namespace OfHumanBack { enum : int { Yes, Trick, Watch, Defend, Hate, Fear, Thank, Never, Why, Think, Unknown, Laugh, Pity, Leave, Use }; }
namespace Army { enum : int { FallIn, Number, Enlist, Duty, Law, Enemy, Desk, Face, Line, Rescue, Pit, Roles, Go, Hit, Again, Back, LostIt, Never, One, Grown, Family, Apply, Vouch, Shared, Elder, Health, Wary, Touched, Punish, Watch }; }
namespace ArmyBack { enum : int { Here, Yes, Afraid, NoWar, Why, Rebel, Quiet, NotAll, How, Shout, Tired, Next, Honour }; }
namespace Save { enum : int { Call, Friends, Quick, Dumped, Boxed, Food, Free, Hurt, Same, Force, Climb, Grab, Pull, Behind, Out, New, Sorry }; }
namespace SaveBack { enum : int { Who, Afraid, Where, Doubt, Box, Kind, No, Take, Go, Thanks }; }
namespace Ways { enum : int { Spot, Unsettled, Vent, VentRue, WhoSaid, NotTrue, Slander, Shun, LeftBehind, Slipped, StillKind, KnewIt, First, Torn, Decided, Why, Better, Worse, NotSuch, SuchToo, Sour, NotMyFault }; }
namespace WaysBack { enum : int { Sorry, SoWhat, Hurt, NotMe, Known, Cold, NotI, Believe, Doubt, WhoIsIt, Listen, Judge }; }
namespace Pet { enum : int { Corners, White, Round, Crumb, Twin, Bounce, Shift, Rubber, Line, Moon, Box, Dust }; }
}  // namespace says
