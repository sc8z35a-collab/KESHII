// Written by tools/voice/pack.py: everything they have words for, in the order of tools/voice/lines.py.
#pragma once
#include <cstdint>

enum class Topic : uint16_t {
    HandNear, Grabbed, Plead, Thrown, Hurt, Torn, PartLost, PartBinned, SleeveTug, Naked,
    Dressed, Stroked, Wiped, Poked, Scissors, Press, Chute, GaveUp, Passed, NotChosen,
    BoxJoy, Boxed, Panic, Contrary, Pocket, NewHome, KnowCruel, KnowKind, Hate, Demand,
    Greet, GreetBack, Chat, ChatBack, Rumour, RumourBack, Insult, InsultBack, Fight, Lose,
    Win, Bully, Bullied, Flee, Help, HelpBack, Plot, PlotFail, Gang, Mine,
    Alone, RoomTake, RoomLost, Rent, RentBack, Guard, Loan, Price, Feeder, Eat,
    BadFood, Play, Bored, Lick, Sleepy, Sick, Old, Muddled, Fly, Filth,
    Cleaning, SeeNaked, Death, Memento, Queue, Run, Door, Found, Armed, Disarm,
    Shake, Dark, Rebel, Unsold, Leaving, Mutter, Hum, Boast, Effort, Shy,
    Fallen, NoArms, Climb, Calm, Boss, Stabbed, Threaten, Comfort, Meet, Mediate,
    MediateBack, Command, CommandBack, LickWound, TearCloth, Bandage, BandageOwn, BandageBack, StripRob, StripBack,
    CellEat, Turf, TurfWarn, Stash, Stolen, CaughtThief, Thief, ThiefBack, Loot, Rescue,
    PullFree, PullFail, Pinned, Freed, BloodSee, Faint, PanicBig, WarnHand, WarnGun, Shot,
    Fever, Infected, Blind, Stroll, Nap, Woken, Explore, Look, BoxWish, Appeal,
    BoxClimb, BoxIn, BoxWar, Negotiate, NegotiateBack, NegotiateNo, Retreat, Study, Cruel, EyeGouge,
    EyeLost, Humiliate, WatchFight, Sorry, SorryBack, Revenge, Panting, CheckWound, Friend, Hug,
    Together, Sacrifice, FriendHurt, DontDie, LastWords, LastReply, CheckAlive, GriefNo, GriefCry, GriefNumb,
    GriefTalk, DragBody, Keepsake, Vow, Console, ConsoleBack, AllAlone, MoveOn, GiftJoy, GiftArmed,
    GiftKeep, GiftTaken, Treated, Trust, Putty, PuttyUse, ShameLong, Coat, Lead, LeadSnap,
    Invent, LeadAsk, Teach, TeachBack, GunOut, Reload, Vacuum, Virus, VirusFear, FlySwat,
    AboutThief, AboutBrute, AboutCruel, AboutKiller, AboutKind, AboutLeader, AboutWeak, AboutHurt, AboutGone, AboutBoxer,
    AboutTraitor, AboutRich, AboutMad, AboutArmed, AboutShame, Inform, Betrayed, Trial, Guilty, Forgive,
    NotMe, Signal, Dig, Spider, Mould, LatchFound, LatchTell, NightCall, Craft, Lore,
    WrongLore, Swindle, Fused, OneOf, BaleJoy, BaleMine, BaleLost, BaleSteal, MikanWant, MikanJoy,
    MikanFull, MikanTaken, Spew, Hot, HotBeg, HotHelp, HotSee, HotAfter, Family, LifeFlash,
    HoldHim, Unhand, HaulOff, PeeNeed, PeeDone, CupJoy, PodJoy, BoxCheer, BoxSqueeze, BoxSqueezeBack,
    BoxWhere, BoxDream, BoxWorry, BoxCalm, BoxBye, BoxWait, BoxHand, BoxThanks, BoxSing, BoxLid,
    Quarrel, QuarrelBack, Provoke, BackDown, CoolOff, TearYou, RipYou, PinYou, Pinned2, Halved,
    HumanOw, HumanStop, HumanWhy, HumanSwear, HumanSorry, SwearKept, SwearBroken, Writhe, StripWail, StripSob,
    StripBeg, StripHate, StripHide, BareLaugh, BareSaw, BareWorry, BareDefend, Kindled, Filthy, Stressed,
    Hungry, Famished, EatOther, EatenAlive, Regrown, DarkForever, BlindFall, ServerWant, ServerMine, ServerShare,
    ServerWait, RollToy, DearTell, DearPlace, DearTaken, DearBack, DearLost, KeepHome, KeepStay, KeepTrip,
    KeepRage, KeepToken, KeepEat, KeepRite, FreeAir, SkySee, SunSee, RoadSee, CarScare, CitySmell,
    RoofSee, GlassSee, PeopleSee, EndlessSee, DrainIn, DrainOut, LostWay, HomeAgain, BeastNear, BeastGrab,
    BeastTold, PlanSolo, MeetOpen, WishStayIn, WishOutIn, WishPark, WishShop, WishFirstRoof, WishByRoad, WishWorks,
    WishFarTown, WishKitchenRaid, WishSunBath, WishClean, WishFeast, WishBuild, WishWatch, WishVisit, PlanYes, PlanNo,
    PlanWorry, PlanSettled, PlanMeet, PlanGo, PlanBack, CommFound, CommSearch, CommAsk, CommTest, CommAnswer,
    CommIn, CommOut, CommWhen, CommMissed, CommExpel, CommLead, Homeless, BegBack, GpsIn, GpsHate,
    GoalBox, GoalFriends, GoalEase, GoalRole, GoalTravel, GoalLong, GoalOwner, GoalRevenge, GoalSurvive, GoalLifted,
    RumourOld,
    Count
};
// What must be so for a sentence to be true (Stage::holds).
enum class Claim : uint8_t { None, Hungry, Sleepless, Quiet, Crowded, Light, Cold, DirtyWall, Struck, Water, Dreamt, YouDressed, YouTilted, MyCorners, Disliked, SawCut, SawGone, PressNoise, Hoard, AtWork, Tired, Healthy, Bleeding, RobbedByHim, SawSteal, Ahead, YouShort, YouFilthy, YouCrying, YouChipped, YouRotten, YouWorn, Scarred, AteWhite, AteBlack, Solitary, Unwatched, TornByHand, Met, OtherBleeds, HurtByHim, SawHim, Night, HasFlies };
