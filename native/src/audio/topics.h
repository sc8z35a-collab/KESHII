// Written by tools/voice/pack.py: everything they have words for, in the order of tools/voice/lines.py.
#pragma once
#include <cstdint>

enum class Topic : uint8_t {
    HandNear, Grabbed, Plead, Thrown, Hurt, Torn, PartLost, PartBinned, SleeveTug, Naked,
    Dressed, Stroked, Wiped, Poked, Scissors, Press, Chute, GaveUp, Passed, NotChosen,
    BoxJoy, Boxed, Panic, Contrary, Pocket, NewHome, KnowCruel, KnowKind, Hate, Demand,
    Greet, GreetBack, Chat, ChatBack, Rumour, RumourBack, Insult, InsultBack, Fight, Lose,
    Win, Bully, Bullied, Flee, Help, HelpBack, Plot, PlotFail, Gang, Mine,
    Alone, RoomTake, RoomLost, Rent, RentBack, Guard, Loan, Price, Feeder, Eat,
    BadFood, Play, Bored, Lick, Sleepy, Sick, Old, Muddled, Fly, Filth,
    Cleaning, SeeNaked, Death, Memento, Queue, Run, Door, Found, Armed, Disarm,
    Shake, Dark, Rebel, Unsold, Leaving, Mutter, Hum, Boast, Effort, Shy,
    Fallen, NoArms, Climb, Calm, Boss, Stabbed, Threaten, Comfort, Meet,
    Count
};
