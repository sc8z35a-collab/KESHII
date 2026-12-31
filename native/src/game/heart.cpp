#include "game/heart.h"

#include "audio/words.h"

namespace heart {
using F = Feel;
using namespace will;

const char* name(Feel f) {
    static const char* N[] = {"calm", "glad", "proud", "tender", "worried", "afraid", "pain", "grief", "angry", "spite", "ashamed", "sorry", "numb", "playful", "curious", "tired", "eager"};
    return f < Feel::Count ? N[int(f)] : "-";
}
static constexpr Mask WARM = of(F::Glad, F::Tender, F::Playful), LOW = of(F::Grief, F::Numb, F::Sorry, F::Ashamed), DREAD = of(F::Afraid, F::Worried), MILD = of(F::Calm, F::Curious, F::Tired), BAD = of(F::Angry, F::Spite),
                      HURTING = of(F::Pain, F::Grief, F::Afraid);

Mask face(Mien m) {
    using enum Mien;
    switch (m) {
        case Calm: return MILD | of(F::Numb, F::Tender, F::Proud, F::Eager);
        case Bored: return of(F::Calm, F::Tired, F::Numb);
        case Curious: return of(F::Calm, F::Curious, F::Eager, F::Playful);
        case Sleepy: return of(F::Tired, F::Calm, F::Numb);
        case Thinking: return of(F::Calm, F::Curious, F::Worried, F::Eager, F::Sorry, F::Proud, F::Tired);
        case Smile: return MILD | WARM | of(F::Proud, F::Eager);
        case Beam: return of(F::Glad, F::Playful, F::Proud, F::Eager);
        case Laugh: return of(F::Glad, F::Playful, F::Spite);
        case Hopeful: return of(F::Glad, F::Eager, F::Tender, F::Curious);
        case Relieved: return of(F::Glad, F::Tender, F::Calm);
        case Tender: return of(F::Tender, F::Glad, F::Calm, F::Sorry, F::Worried);
        case Proud: return of(F::Proud, F::Glad, F::Calm, F::Eager);
        case Smug: return of(F::Proud, F::Spite, F::Playful);
        case Sneer: case Scornful: return of(F::Spite, F::Angry);
        case TongueOut: return of(F::Playful, F::Spite);
        case Wink: return of(F::Playful, F::Glad);
        case Gloat: return of(F::Spite);
        case Greedy: return of(F::Eager, F::Spite);
        case Innocent: return of(F::Playful, F::Ashamed, F::Calm, F::Sorry, F::Spite);
        case High: return of(F::Glad, F::Playful, F::Eager, F::Calm, F::Proud);
        case Scheming: return of(F::Spite, F::Eager, F::Curious, F::Playful, F::Calm);
        case Annoyed: return of(F::Angry, F::Spite, F::Tired);
        case Glare: case Furious: case Roar: case Grudge: return BAD;
        case Jealous: return of(F::Angry, F::Spite, F::Eager);
        case Uneasy: return of(F::Worried, F::Afraid, F::Sorry, F::Ashamed, F::Eager);
        case Nervous: return DREAD | of(F::Ashamed, F::Sorry);
        case Wary: return DREAD | of(F::Curious, F::Angry);
        case Dread: return DREAD;
        case Terror: case Panic: case Frozen: case Cower: return of(F::Afraid);
        case Horror: return DREAD | of(F::Grief);
        case Begging: return DREAD | of(F::Eager, F::Sorry, F::Pain);
        case Bashful: return of(F::Ashamed, F::Tender, F::Glad, F::Sorry);
        case Mortified: return of(F::Ashamed, F::Sorry);
        case Indignant: return of(F::Ashamed, F::Angry);
        case Sad: return LOW | of(F::Worried, F::Pain);
        case Weeping: return LOW | HURTING | of(F::Worried);
        case Bawling: return HURTING | of(F::Ashamed);
        case Grief: case Despair: return of(F::Grief, F::Numb);
        case Hollow: return of(F::Numb, F::Grief, F::Tired, F::Pain);
        case Resigned: return LOW | of(F::Tired);
        case Lifeless: return of(F::Numb, F::Tired);
        case Forlorn: return LOW | of(F::Worried, F::Eager);
        default: return ANY;                    // wincing, choking, sleeping, starting at a bang: that is the body
    }
}
Mask hand(Act a) {
    using enum Act;
    switch (a) {
        case Cheer: case FistPump: case Clap: case HighFive: case WaveBoth: case Dance: return of(F::Glad, F::Playful, F::Proud, F::Eager);
        case Juggle: case Swim: case BellyDrum: case March: case Conduct: case Balance: return of(F::Glad, F::Playful, F::Proud, F::Calm, F::Curious);
        case HoldSides: return of(F::Glad, F::Playful, F::Spite);
        case HeartArms: return of(F::Tender, F::Glad, F::Playful);
        case ArmsWide: return WARM | of(F::Proud, F::Eager);
        case PointLaugh: case SlowClap: case Akanbe: return of(F::Spite, F::Playful);
        case Flick: return of(F::Spite, F::Playful, F::Angry);
        case Shrug: return MILD | of(F::Spite, F::Playful, F::Numb, F::Proud, F::Glad);
        case FingerWag: return of(F::Calm, F::Spite, F::Playful, F::Proud, F::Angry, F::Curious, F::Worried, F::Tender);
        case MoneyRub: return of(F::Eager, F::Spite, F::Calm, F::Proud);
        case RubHands: return of(F::Eager, F::Glad, F::Playful, F::Spite, F::Proud);
        case ChestThump: case Flex: return of(F::Proud, F::Glad, F::Playful, F::Angry, F::Tender);
        case HandsHips: return of(F::Proud, F::Angry, F::Calm, F::Spite, F::Playful, F::Glad);
        case HandsBehind: return MILD | of(F::Playful, F::Proud, F::Glad);
        case Steeple: return of(F::Calm, F::Curious, F::Spite, F::Eager, F::Proud);
        case Crossed: return MILD | BAD | of(F::Proud);
        case Fists: case ShakeFist: case CrackFists: return BAD;
        case ShadowBox: return of(F::Angry, F::Playful, F::Proud, F::Eager, F::Spite);
        case HugSelf: return HURTING | LOW | of(F::Worried, F::Tired, F::Tender);
        case BiteFingers: case NibbleNails: case WringHands: case TugCollar: case BiteFist: return DREAD | LOW | of(F::Pain);
        case CoverEars: case ClaspOverhead: case ArmOverBrow: case DragCheeks: case FrozenHands: case PeekFingers: case PointTremble: return DREAD | of(F::Grief, F::Pain, F::Ashamed);
        case Clasp: return DREAD | of(F::Eager, F::Sorry, F::Tender, F::Grief, F::Glad);
        case Beg: case Supplicate: return DREAD | of(F::Sorry, F::Eager, F::Pain, F::Grief, F::Ashamed);
        case Grovel: return of(F::Sorry, F::Afraid, F::Ashamed, F::Pain);
        case RubArm: return MILD | LOW | of(F::Worried, F::Pain);
        case DrumFingers: return of(F::Calm, F::Angry, F::Tired, F::Curious, F::Eager);
        case ClawHead: case ArmsToHeaven: case FaceBuried: case ReachNothing: case HeadInHands: case HugLow: return HURTING | LOW | of(F::Worried);
        case PoundGround: return HURTING | LOW | of(F::Angry);
        case WipeTears: case SmearEyes: case BawlRub: case BawlSky: return HURTING | LOW | of(F::Worried);
        case DangleForward: case PalmsUpLimp: case TrailingArm: case SlowDrop: case HandsLap: return LOW | of(F::Tired, F::Pain, F::Calm);
        case NapeCover: return of(F::Ashamed, F::Sorry, F::Calm, F::Glad);
        case Facepalm: return of(F::Ashamed, F::Sorry, F::Tired, F::Spite, F::Calm, F::Worried);
        case HandOnChest: return ANY & ~(BAD | of(F::Playful));
        case Pat: return WARM | of(F::Worried, F::Grief, F::Sorry, F::Calm, F::Proud, F::Afraid, F::Pain, F::Tired);      // or itself, where it hurts
        case StrokeHead: case HoldHand: case Cradle: case Hug: return WARM | of(F::Worried, F::Grief, F::Sorry, F::Calm, F::Proud, F::Afraid);
        case Stretch: case YawnCover: return MILD | of(F::Glad);
        case Sway: case TapHead: return MILD | of(F::Playful, F::Glad);
        case Peer: case Telescope: case ChinRub: case Listen: return MILD | DREAD | of(F::Eager, F::Playful, F::Proud);
        case Wave: case Beckon: return ANY & ~(LOW | BAD | of(F::Pain));
        case ThumbUp: return of(F::Glad, F::Proud, F::Tender, F::Playful, F::Calm, F::Eager);
        case ThumbDown: return BAD;
        case ShooAway: return BAD | of(F::Afraid, F::Pain, F::Tired);
        default: return ANY;                    // work, blows, holding a wound, hiding what is bare
    }
}
Mask cry(Voice v) {
    using enum Voice;
    switch (v) {
        case Laugh: return of(F::Glad, F::Playful, F::Spite, F::Proud);
        case Happy: return WARM | of(F::Proud, F::Eager);
        case Taunt: return BAD | of(F::Playful);
        case Angry: return BAD;
        case Sob: return HURTING | LOW | of(F::Worried);
        case Whimper: return HURTING | LOW | of(F::Worried);
        case Plead: case Beg: return HURTING | of(F::Sorry, F::Worried, F::Eager, F::Ashamed);
        case Sigh: return MILD | LOW | of(F::Worried, F::Glad);
        case Hum: return MILD | of(F::Glad, F::Playful, F::Proud);
        case Boast: return of(F::Proud, F::Glad, F::Playful, F::Spite);
        case Shy: return of(F::Ashamed, F::Sorry, F::Tender, F::Glad);
        default: return ANY;
    }
}
Sort sort(Deed d) {
    switch (d) {
        case D_HELP: case D_COMFORT: case D_SHARE: case D_SAVE: case D_NURSE: case D_SHIELD: case D_DRAG: case D_LICKWOUND: case D_DRESS: case D_FREE: case D_HUG: case D_CONSOLE: case D_ATTEND: case D_PUTTY: case D_CHECK: case D_ASK: case D_CALL: return Sort::Help;
        case D_INSULT: case D_MOCK: case D_SHOVE: case D_FIGHT: case D_BULLY: case D_SKIN: case D_STAB: case D_THREAT: case D_TRAP: case D_GOUGE: case D_HUMILIATE: case D_SHOOT: case D_HOLDARM: case D_HAULOFF: case D_QUARREL: case D_GRAPPLE:
        case D_GLARE: case D_VOW: case D_OFFER: case D_RAID: return Sort::Harm;
        case D_ROB: case D_TOLL: case D_BURGLE: case D_STRIPROB: case D_LOOT: case D_SWINDLE: return Sort::Take;
        case D_GREET: case D_CHAT: case D_RUMOUR: case D_TEACH: case D_HIRE: case D_BORROW: case D_TELLON: return Sort::Talk;
        case D_PLAY: case D_ADVENTURE: case D_HUM: case D_STRUT: case D_FEAST: return Sort::Fun;
        default: return Sort::Own;
    }
}
Mask deed(Deed d) {
    // nobody fetches a snack or strolls about with somebody dying before his eyes, or tidies up in the middle of a rage
    constexpr Mask EASY = ANY & ~(HURTING | BAD | of(F::Worried, F::Sorry, F::Ashamed, F::Numb));
    switch (d) {
        case D_HELP: case D_COMFORT: case D_NURSE: case D_FREE: case D_DRESS: case D_LICKWOUND: case D_DRAG: case D_CHECK: return ANY & ~(BAD | of(F::Playful, F::Numb));
        case D_SAVE: case D_RAID: case D_FEND: return ANY;                                     // it has made up its mind before: fear and pain come along
        case D_SHIELD: case D_MEDIATE: return ANY & ~of(F::Spite, F::Playful, F::Numb);
        case D_ASK: return ANY & ~(BAD | of(F::Numb));
        case D_CALL: return ANY & ~of(F::Spite, F::Playful, F::Numb, F::Glad);
        case D_EYE: return ANY & ~of(F::Numb);
        case D_HUG: return ANY & ~(BAD | of(F::Numb));                                         // in fear and in pain one clings to somebody
        case D_SHARE: case D_CONSOLE: case D_ATTEND: case D_TEACH: return ANY & ~(BAD | of(F::Afraid, F::Numb, F::Pain));
        case D_PLAY: case D_HUM: case D_STRUT: case D_FEAST: case D_APPEAL: case D_CRAFT: case D_INVENT: case D_WEB: case D_MAKE: return EASY;
        case D_STROLL: return ANY & ~of(F::Worried, F::Afraid, F::Pain);                       // in grief one walks up and down, too
        case D_EXPLORE: case D_ADVENTURE: case D_WANDER: case D_PATROL: case D_BALE: case D_NEST: case D_STASH: case D_CLAIM: case D_STAKE: case D_SCRUB: case D_HOARD: return ANY & ~(of(F::Worried, F::Afraid, F::Pain) | of(F::Grief));
        case D_CHAT: return ANY & ~(of(F::Pain, F::Afraid) | BAD | of(F::Numb, F::Worried));        // grief wants to be told
        case D_GREET: case D_RUMOUR: return ANY & ~(HURTING | BAD | of(F::Numb, F::Worried));
        case D_EAT: case D_SEEK: return ANY & ~(of(F::Worried, F::Afraid));
        case D_INSULT: case D_SHOVE: case D_FIGHT: case D_BULLY: case D_SKIN: case D_GLARE: case D_QUARREL: case D_GRAPPLE: case D_HOLDARM: case D_HAULOFF: return ANY & ~(of(F::Worried, F::Tender, F::Sorry, F::Grief, F::Numb, F::Glad));
        case D_MOCK: case D_HUMILIATE: case D_GOUGE: return ANY & ~(HURTING | of(F::Worried, F::Tender, F::Sorry, F::Numb, F::Ashamed));
        case D_ROB: case D_TOLL: case D_BURGLE: case D_STRIPROB: case D_LOOT: case D_SWINDLE: case D_TRAP: return ANY & ~(of(F::Worried, F::Tender, F::Sorry, F::Grief, F::Numb, F::Glad));
        case D_THREAT: case D_STAB: case D_SHOOT: return ANY & ~of(F::Worried, F::Tender, F::Sorry, F::Glad, F::Playful, F::Numb);
        case D_SORRY: return ANY & ~BAD;
        case D_CHERISH: return ANY & ~(BAD | of(F::Worried, F::Afraid, F::Numb));
        case D_KEEP: return ANY & ~(BAD | of(F::Playful));
        case D_JOURNEY: case D_SERVER: return ANY & ~(of(F::Worried, F::Pain) | of(F::Grief));
        case D_SLEEP: return ANY & ~(BAD | of(F::Worried, F::Afraid));
        default: return ANY;
    }
}
Feel brings(Deed d) {
    switch (d) {
        case D_INSULT: case D_SHOVE: case D_FIGHT: case D_GLARE: case D_SWAT: case D_STAB: case D_WALL: case D_STRIKE: case D_THREAT: case D_VOW: case D_SHOOT: case D_QUARREL: case D_GRAPPLE: case D_KNOCK: case D_RECLAIM: case D_DEFEND: return F::Angry;
        case D_MOCK: case D_BULLY: case D_SKIN: case D_TRAP: case D_GOUGE: case D_HUMILIATE: case D_STRIPROB: case D_ROB: case D_TOLL: case D_HOLDARM: case D_HAULOFF: case D_SWINDLE: return F::Spite;
        case D_FLEE: case D_HIDE: case D_BOLT: case D_RETREAT: case D_OFFER: case D_BEG: case D_SLIP: return F::Afraid;
        case D_HELP: case D_NURSE: case D_DRAG: case D_FREE: case D_CHECK: case D_SHIELD: case D_MEDIATE: case D_WARN: case D_ASK: case D_CALL: return F::Worried;
        case D_COMFORT: case D_SHARE: case D_HUG: case D_CONSOLE: case D_SEEKHAND: case D_CHERISH: return F::Tender;
        case D_SOB: case D_MOURN: case D_ATTEND: case D_HAUL: case D_SULK: case D_KEEP: case D_BEGHOME: return F::Grief;
        case D_SORRY: return F::Sorry;
        case D_STRUT: case D_COMMAND: case D_RALLY: case D_CLAIM: case D_STAKE: case D_TEACH: return F::Proud;
        case D_PLAY: return F::Playful;
        case D_HUM: case D_FEAST: case D_NEST: case D_WARM: return F::Glad;
        case D_EAT: case D_SEEK: case D_HOARD: case D_APPEAL: case D_BOARD: case D_ASKLEAD: case D_ESCAPE: case D_PLOT: case D_BALE: case D_BURGLE: case D_LOOT: case D_DIG: case D_STASH: case D_SERVER: return F::Eager;
        case D_EYE: case D_LOOK: case D_EXPLORE: case D_ADVENTURE: case D_WATCH: case D_CRAFT: case D_INVENT: case D_JOURNEY: return F::Curious;
        case D_SLEEP: case D_PANT: return F::Tired;
        case D_CHECKUP: case D_LICKWOUND: return F::Pain;
        default: return F::Count;
    }
}
const moods::Mood& mood(Topic t, int odd) { return odd > 0 && odd < int(std::size(moods::ODD)) ? moods::ODD[odd] : moods::FEELS[std::min(size_t(t), std::size(moods::FEELS) - 1)]; }
Mask words(Topic t) { return t < Topic::Count ? mood(t, 0).feel : ANY; }
Sense sense(Topic t, int odd) {
    if (t >= Topic::Count) return {};
    const moods::Mood& m = mood(t, odd);
    return {Speech(m.act), Hearer(m.to)};
}
static_assert(std::size(moods::FEELS) == size_t(Topic::Count));
Mask tone(char t) {
    switch (t) {
        case 'h': return of(F::Glad, F::Tender, F::Playful, F::Eager, F::Calm, F::Curious, F::Proud);
        case 's': return of(F::Grief, F::Worried, F::Tired, F::Sorry, F::Calm, F::Numb, F::Tender, F::Afraid, F::Pain);
        case 'a': return of(F::Angry, F::Spite, F::Grief, F::Pain, F::Proud, F::Ashamed);
        case 'f': return of(F::Afraid, F::Worried, F::Pain, F::Grief, F::Curious, F::Calm, F::Tired);
        case 'd': return of(F::Spite, F::Angry, F::Proud, F::Calm, F::Tired, F::Curious, F::Afraid);
        case 'u': return ANY & ~of(F::Numb);
        case 'c': return of(F::Tender, F::Worried, F::Calm, F::Glad, F::Sorry, F::Curious, F::Grief, F::Tired);
        case 'p': return of(F::Proud, F::Eager, F::Glad, F::Calm, F::Angry, F::Curious, F::Tender);
        case 'g': return of(F::Sorry, F::Ashamed, F::Grief, F::Tender, F::Worried, F::Afraid, F::Calm);
        case 'k': return ANY & ~of(F::Numb, F::Pain);
        case 'x': return of(F::Numb, F::Grief, F::Afraid, F::Tired, F::Worried, F::Pain, F::Playful, F::Calm);
        case 'e': return of(F::Pain, F::Tired, F::Grief, F::Afraid, F::Numb, F::Worried, F::Calm);
        default: return ANY;
    }
}
Mask words(Move m, int arg) {
    // said because it has to be said, whatever it feels like: orders, answers to them, and what gets somebody out of danger
    if (m == Move::Army || m == Move::ArmyBack || m == Move::Save || m == Move::SaveBack || m == Move::Lead || m == Move::Follow) return ANY;
    if (m >= says::WORD_FIRST && m < Move::Count) return tone(says::WORDS[says::BASE[int(m)] + arg - says::BASE[int(says::WORD_FIRST)]].tone);
    using enum Move;
    constexpr Mask OPEN = ANY & ~(HURTING | BAD | of(F::Numb)), CARING = of(F::Tender, F::Worried, F::Calm, F::Sorry, F::Glad, F::Curious, F::Grief, F::Tired);
    auto state = [](int s) {
        namespace S = says::State;
        switch (s) {
            case S::Great: case S::High: return WARM | of(F::Proud, F::Eager);
            case S::Pain: case S::Bleeding: case S::Sick: return HURTING | of(F::Worried, F::Tired, F::Numb, F::Ashamed, F::Angry);
            case S::Hungry: return of(F::Eager, F::Tired, F::Calm, F::Grief, F::Numb, F::Curious, F::Pain);
            case S::Scared: return DREAD | of(F::Grief, F::Pain);
            case S::Lonely: case S::Sad: case S::Grief: return LOW | of(F::Worried, F::Pain, F::Tired);
            case S::Angry: return BAD | of(F::Ashamed, F::Grief, F::Pain);
            case S::Ashamed: return of(F::Ashamed, F::Sorry, F::Afraid, F::Grief);
            case S::Private: return ANY & ~WARM;
            case S::Bored: case S::Sleepy: case S::Tired: case S::Old: return MILD | of(F::Numb, F::Grief, F::Playful, F::Eager);
            default: return ANY & ~(HURTING | BAD);
        }
    };
    switch (m) {
        case Hail: case HailBack: return arg == says::Hail::Foe ? ANY & ~(WARM | HURTING) : OPEN;
        case AskState: case Care: return CARING | (m == Care && (arg == says::State::Great || arg == says::State::Fine) ? of(F::Playful, F::Proud) : 0u);
        case State: return state(arg);
        case Scorn: case Tease: return of(F::Spite, F::Angry, F::Playful, F::Proud);
        case Past: { namespace X = says::Past; return (arg >= X::FedThem && arg <= X::SavedUnknown) || arg == X::Won || arg == X::Fled ? ANY & ~(BAD | HURTING) : arg == X::Nothing ? ANY : ANY & ~WARM; }
        case PastFelt: { namespace P = says::PastFelt; return arg == P::Happy || arg == P::Warm ? ANY & ~(BAD | HURTING) : ANY & ~of(F::Glad, F::Playful); }
        case React: { const int how = arg % 5, kind = arg / 5; return how == 0 ? ANY & ~of(F::Tired) : how == 1 ? (kind >= says::News::Weak ? of(F::Worried, F::Grief, F::Tender, F::Afraid, F::Calm, F::Curious) : ANY & ~HURTING) : how == 2 ? BAD | MILD | of(F::Proud, F::Playful, F::Eager) : ANY & ~HURTING; }
        case Propose: case Urge: case Counter: case Agree: {
            namespace Q = says::Propose;
            if (arg == Q::Attack || arg == Q::Rob) return BAD | of(F::Eager, F::Proud, F::Calm, F::Curious);
            if (arg == Q::Rescue || arg == Q::Dress) return ANY & ~(BAD | of(F::Playful, F::Numb));
            if (arg == Q::Hide || arg == Q::Escape || arg == Q::Beg || arg == Q::Guard || arg == Q::Gang) return ANY & ~of(F::Numb, F::Playful);
            return OPEN | of(F::Tired);
        }
        case PaidBack: return ANY & ~of(F::Numb, F::Grief);      // a debt is paid with a sour face too
        case Give: case Welcome: case LaughOff: case Praise: case Flattered: return OPEN;
        case Thanks: return ANY & ~(BAD | of(F::Numb));
        case Accuse: case NoForgive: return BAD | of(F::Grief, F::Pain, F::Ashamed, F::Afraid);
        case Admit: case Excuse: return LOW | DREAD | of(F::Calm, F::Tender, F::Pain);
        case Forgive: return ANY & ~(BAD | of(F::Numb));
        case Promise: return ANY & ~(BAD | of(F::Numb, F::Playful));
        case Retort: return BAD | of(F::Ashamed, F::Proud, F::Grief, F::Playful);
        case Heed: return ANY & ~(BAD | WARM);
        case Scoff: return of(F::Proud, F::Spite, F::Angry, F::Playful, F::Calm, F::Tired, F::Glad);
        case NoTalk: { namespace T = says::NoTalk; return arg == T::Angry || arg == T::Hate ? BAD | of(F::Ashamed) : arg == T::Sad ? LOW | of(F::Pain, F::Tired) : arg == T::Scared ? DREAD | of(F::Pain) : ANY; }
        case Bye: return arg == says::Bye::Cold ? ANY & ~WARM : arg == says::Bye::Sad ? LOW | DREAD | of(F::Pain, F::Tired) : OPEN | of(F::Worried);
        case Aizuchi: return arg == says::Aizuchi::Sorrow ? ANY & ~(BAD | of(F::Playful, F::Proud)) : ANY;
        case Pain: return HURTING | of(F::Angry, F::Numb, F::Worried);
        case Dread: return DREAD | of(F::Pain, F::Grief);
        case Tale: case AskView: case View: return ANY & ~(HURTING | BAD);
        default: return ANY;
    }
}
const bool* faces(Feel f) {
    static const auto T = [] { std::array<std::array<bool, MIENS>, FEELS> t{}; for (int i = 0; i < FEELS; i++) for (int k = 0; k < MIENS; k++) t[size_t(i)][size_t(k)] = face(Mien(k)) & one(Feel(i)); return t; }();
    return T[size_t(f)].data();
}
static const std::vector<Act>& own(Feel f) {
    using enum Act;
    static const std::vector<Act> T[FEELS] = {
        {HandsBehind, RubArm, ChinRub, Shrug, TapHead},          // calm
        {ArmsWide, HandOnChest, RubHands, FistPump},             // glad
        {HandsHips, ChestThump, Flex},                           // proud
        {HandOnChest, Clasp, HugSelf},                           // tender
        {WringHands, Clasp, HandOnChest, BiteFingers, ClawHead}, // worried
        {HugSelf, FrozenHands, BiteFingers, WringHands},         // afraid
        {HugLow, HugSelf, ClawHead, HandOnChest},                // in pain
        {WipeTears, HandsLap, HugLow, FaceBuried},               // grieving
        {Fists, CrackFists, HandsHips, DrumFingers},             // angry
        {Crossed, SlowClap, HandsHips, RubHands},                // spiteful
        {NapeCover, FaceBuried, HugSelf, TugCollar},             // ashamed
        {Clasp, NapeCover, HandsLap, WringHands},                // sorry
        {DangleForward, HandsLap, PalmsUpLimp},                  // numb
        {Sway, March, HandsBehind, Balance},                     // playful
        {Peer, ChinRub, Telescope, Listen},                      // curious
        {Stretch, HandsLap, YawnCover, DangleForward},           // tired
        {RubHands, Clasp, DrumFingers},                          // eager
    };
    return T[size_t(f)];
}
Act gesture(Feel f, int k) { return own(f)[size_t(k) % own(f).size()]; }
int gestures(Feel f) { return int(own(f).size()); }
Voice voice(Feel f) {
    using enum Voice;
    static const Voice T[FEELS] = {None, Happy, Boast, Happy, Gasp, Whimper, Moan, Sob, Angry, Taunt, Shy, Sigh, Sigh, Laugh, None, Sigh, None};
    return T[size_t(f)];
}
Mien look(Feel f, float p) {
    using enum Mien;
    static const Mien T[FEELS][2] = {{Calm, Calm}, {Smile, Beam}, {Proud, Proud}, {Tender, Tender}, {Uneasy, Dread}, {Nervous, Dread}, {Wince, Grimace}, {Sad, Weeping}, {Annoyed, Glare}, {Sneer, Scornful}, {Bashful, Mortified}, {Uneasy, Sad}, {Hollow, Hollow}, {Wink, Laugh}, {Curious, Curious}, {Sleepy, Sleepy}, {Hopeful, Hopeful}};
    return T[size_t(f)][p > 0.55f];
}
bool clash(Feel a, Feel b) {
    if (a == b) return false;
    const Mask m = of(a, b);
    auto both = [&](Mask x, Mask y) { return (one(a) & x && one(b) & y) || (one(b) & x && one(a) & y); };
    (void)m;
    constexpr Mask GAY = of(F::Glad, F::Playful, F::Proud);
    return both(GAY, HURTING | LOW | DREAD) || both(of(F::Tender, F::Worried, F::Sorry), BAD) || both(BAD, of(F::Glad, F::Playful)) || both(of(F::Curious, F::Eager, F::Calm, F::Tired), of(F::Grief, F::Pain, F::Afraid));
}
}  // namespace heart
