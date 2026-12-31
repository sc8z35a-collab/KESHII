// What it knows, remembers, does and means, put into words of its own: when it was, where, who did it to whom, from whom it has that, and why it
// does what it is doing. The meaning of what is said (Line) is what the other one understands; the words are made here, out of the memory itself.
#include <utility>
#include "game/phrase.h"
#include "game/stage.h"

using namespace mind;
using phrase::Said;
using phrase::Turn;
using phrase::Way;
using W = std::string;

namespace {
// What happened, as something somebody does. obj: what of the other one it is about ("" the whole of him); good: a kindness, said as one.
struct Act_ { Stim s; const char *obj, *verb; bool good = false, together = false; };
constexpr Act_ ACTS[] = {
    {S_PUNCHED, "", "なぐる"}, {S_PUSHED, "", "突き飛ばす"}, {S_HELPED, "", "助ける/1", true}, {S_COMFORTED, "", "なぐさめる/1", true}, {S_CONSOLED, "", "なぐさめる/1", true}, {S_MOCKED, "", "ばかにする/s"}, {S_ROBBED, "カス", "取る"},
    {S_BURGLED, "かくしておいたカス", "盗む"}, {S_STABBED, "", "刺す"}, {S_SHOT, "", "撃つ"}, {S_PINNED, "", "はりつけにする/s"}, {S_HUMILIATED, "服", "はぎ取る"}, {S_SLEEVE_OFF, "服", "はがす"}, {S_SLEEVE_ON, "服", "着せる/1", true},
    {S_DRESSED_WOUND, "傷", "手当てする/s", true}, {S_NURSED, "", "看病する/s", true}, {S_HUGGED, "", "抱きしめる/1", true}, {S_RESCUED, "", "助け出す", true}, {S_GIFT, "", "かわいがる", true}, {S_GIFT_TAKEN, "もらったもの", "取り上げる/1"},
    {S_BETRAYED, "", "裏切る"}, {S_ACCUSED, "", "うたがう"}, {S_JUDGED, "", "さばく"}, {S_FORGIVEN, "", "ゆるす", true}, {S_EYE_LOST, "目", "つぶす"}, {S_TRESPASS, "縄張り", "荒らす"}, {S_PAID, "カス", "分ける/1", true}, {S_HELD_FAST, "", "押さえつける/1"},
    {S_THROWN, "", "投げる/1"}, {S_TEAR, "体", "ちぎる"}, {S_CUT, "体", "切る"}, {S_KNIFE_CUT, "体", "切る"}, {S_STROKE, "", "なでる/1", true}, {S_WIPED, "体", "ふく", true}, {S_SQUEEZE, "", "にぎりしめる/1"}, {S_SHAKE, "", "振り回す"}, {S_POKE, "", "つつく"},
    {S_CHUTE_DROP, "", "廃棄の穴に落とす"}, {S_BOXED, "", "箱に入れる/1", true}, {S_LIFT, "", "持ち上げる/1"}, {S_GRAB, "", "つかむ"}, {S_CALMED, "", "落ち着かせる/1", true}, {S_WARNED, "", "かばう", true}, {S_AIMED, "", "ねらう"}, {S_COVERED, "", "かくまう", true},
    {S_BALE_LOST, "わらの寝床", "取り上げる/1"}, {S_MIKAN_LOST, "みかん", "取り上げる/1"}, {S_PLAYED, "", "遊ぶ", true, true}, {S_TALKED, "", "話す", true, true}, {S_LIFT_REJECT, "", "はねのける/1"}, {S_SLEEVE_TUG, "服", "引っぱる"},
};
const Act_* actOf(int s) { for (const Act_& a : ACTS) if (int(a.s) == s) return &a; return nullptr; }
// What just happens, with nobody who does it: said of the one it happens to.
struct Fate { Stim s; const char* verb; };
constexpr Fate FATES[] = {
    {S_FALL, "高い所から落ちる/1"}, {S_IMPACT, "床に、たたきつけられる/1"}, {S_WON_FIGHT, "けんかに勝つ"}, {S_ESCAPED, "逃げ出す"}, {S_TRAPPED, "閉じこめられる/1"}, {S_SICK, "病気になる"}, {S_PART_LOST, "体を、なくす"}, {S_PRESSED, "つぶされる/1"}, {S_NOT_CHOSEN, "選ばれない/x"},
    {S_FLY_PECK, "ハエに、つつかれる/1"}, {S_ATE_WHITE, "白いカスを食べる/1"}, {S_ATE_BLACK, "黒いカスを食べる/1"}, {S_ATE_MIKAN, "みかんを食べる/1"}, {S_BURN, "やけどする/s"}, {S_PIT_ARRIVE, "廃棄所に落とされる/1"}, {S_NAKED, "はだかになる"}, {S_HOME, "この家に来る/k"},
    {S_ROOM_GOT, "自分の部屋をもらう"}, {S_ROOM_LOST, "部屋を取られる/1"}, {S_BALE_GOT, "わらの寝床をもらう"}, {S_GLASS_TAP, "ガラスを、たたかれる/1"}, {S_BLACKOUT, "まっ暗になる"}, {S_SEE_DEATH, "死ぬ"}, {S_FRIEND_DEAD, "死ぬ"}, {S_FRIEND_DYING, "死にかける/1"}, {S_CHUTE_DROP, "廃棄の穴に落ちる/1"},
};
const Fate* fateOf(int s) { for (const Fate& f : FATES) if (int(f.s) == s) return &f; return nullptr; }

constexpr const char* PLACES[] = {"ここ", "あっちのほう", "上の階", "下の階", "はしごのとこ", "個室", "扉の前", "すみっこ", "えさ場", "ガラスぎわ", "縄張り", "排水口のそば", "昇降台のそば", "つぶす機械のそば", "壁ぎわ", "落とし穴のそば", "ベルトの上", "検品台の上", "箱のそば", "机の上", "血だまりのそば", "死体のそば"};
constexpr const char* SPOTS[] = {"お気に入りの場所", "縄張り", "机の上", "台所", "ベッドの上", "玄関", "床の上", "あの場所", "居間", "風呂場", "ベランダ", "階段", "道路", "道ばた", "アスファルトの上", "建物のまわり", "駐車場", "看板の下", "ビルのすきま", "空の下", "日なた", "排気口のそば", "町の中", "一階の屋根",
                                 "ガラス張りの店の前", "人ごみの中", "どこまでも続く道", "公園", "店の前", "排水溝", "ベルトの上", "検品台", "検品台の壁ぎわ", "掲示板の前", "箱の中", "工場の床", "機械の部屋", "廃棄所の壁ぎわ", "廃棄所の底"};
static_assert(std::size(SPOTS) == size_t(life::Spot::Count));

// What a deed is called. {o}: the other one; without anybody that part falls away.
struct Does { will::Deed d; const char* verb; const char* alone; };
using namespace will;
constexpr Does DOES[] = {
    {D_REST, "ひと休みする/s", nullptr}, {D_LOOK, "まわりを見回す", nullptr}, {D_WANDER, "ぶらぶら歩く", nullptr}, {D_GREET, "{o}にあいさつする/s", "だれかにあいさつする/s"}, {D_CHAT, "{o}と話す", "だれかと話す"}, {D_RUMOUR, "{o}のうわさをする/s", "うわさ話をする/s"},
    {D_INSULT, "{o}に文句を言う", "文句を言う"}, {D_MOCK, "{o}をからかう", "からかう"}, {D_SHOVE, "{o}を突き飛ばす", "突き飛ばす"}, {D_FIGHT, "{o}と決着をつける/1", "けんかする/s"}, {D_BULLY, "{o}を痛い目にあわせる/1", "思い知らせる/1"}, {D_SKIN, "{o}の服をはぐ", "服をはぐ"}, {D_ROB, "{o}のカスをいただく", "カスをいただく"},
    {D_FLEE, "逃げる/1", nullptr}, {D_HIDE, "隠れる/1", nullptr}, {D_HELP, "{o}を助ける/1", "助ける/1"}, {D_COMFORT, "{o}をなぐさめる/1", "なぐさめる/1"}, {D_SHARE, "{o}にカスを分ける/1", "カスを分ける/1"}, {D_EAT, "カスを食う", nullptr}, {D_SEEK, "食いもんをさがす", nullptr}, {D_HOARD, "カスをためておく", nullptr},
    {D_TOLL, "{o}から通行料を取る", "通行料を取る"}, {D_CLAIM, "自分の場所を決める/1", nullptr}, {D_HOLD, "自分の場所を守る", nullptr}, {D_HIRE, "{o}をやとう", "だれかをやとう"}, {D_BORROW, "{o}にカスを借りる/1", "カスを借りる/1"}, {D_ESCAPE, "ここから抜け出す", nullptr}, {D_PLOT, "{o}と作戦を立てる/1", "作戦を立てる/1"}, {D_RALLY, "みんなを集める/1", nullptr},
    {D_LICK, "壁をなめる/1", nullptr}, {D_GROOM, "体をきれいにする/s", nullptr}, {D_SCRUB, "よごれを落とす", nullptr}, {D_SLEEP, "寝る/1", nullptr}, {D_PLAY, "遊ぶ", nullptr}, {D_HUM, "鼻歌を歌う", nullptr}, {D_SULK, "ひとりで、ふてくされる/1", nullptr}, {D_GLARE, "{o}をにらむ", "にらむ"}, {D_MOURN, "{o}をとむらう", "死んだやつをとむらう"}, {D_SWAT, "ハエを追いはらう", nullptr}, {D_EATFLY, "ハエを食う", nullptr},
    {D_PICK, "武器を拾う", nullptr}, {D_STAB, "{o}を刺す", "刺す"}, {D_THREAT, "{o}をおどす", "おどす"}, {D_WALL, "壁を調べる/1", nullptr}, {D_BEG, "人間に頼みこむ", nullptr}, {D_STRIKE, "人間に仕返しする/s", nullptr}, {D_BOLT, "扉から飛び出す", nullptr}, {D_KNOCK, "ガラスをたたく", nullptr}, {D_TRAP, "{o}をわなにかける/1", "わなにかける/1"}, {D_NURSE, "{o}の傷を手当てする/s", "傷を手当てする/s"},
    {D_SHIELD, "{o}をかばう", "かばう"}, {D_OFFER, "{o}を身代わりに差し出す", "身代わりを差し出す"}, {D_DRAG, "{o}を安全な所まで運ぶ", "けが人を運ぶ"}, {D_STROLL, "{o}と散歩する/s", "散歩する/s"}, {D_EXPLORE, "知らない所を見に行く", nullptr}, {D_PATROL, "見回りをする/s", nullptr}, {D_STRUT, "いいところを見せつける/1", nullptr}, {D_PANT, "息をととのえる/1", nullptr}, {D_CHECKUP, "体の具合をたしかめる/1", nullptr}, {D_LICKWOUND, "傷をなめる/1", nullptr}, {D_DRESS, "傷をしばる", nullptr},
    {D_SOB, "泣く", nullptr}, {D_TELLON, "{o}のことを言いつける/1", "言いつける/1"}, {D_MEDIATE, "けんかを止める/1", nullptr}, {D_COMMAND, "みんなに指図する/s", nullptr}, {D_NEGOTIATE, "{o}と話をつける/1", "話をつける/1"}, {D_RETREAT, "うしろに下がる", nullptr}, {D_WATCH, "見張る", nullptr}, {D_SORRY, "{o}にあやまる", "あやまる"}, {D_STAKE, "縄張りに印をつける/1", nullptr}, {D_STASH, "カスをかくす", nullptr}, {D_BURGLE, "{o}のかくし場所をあさる", "かくし場所をあさる"},
    {D_STRIPROB, "{o}の身ぐるみをはぐ", "身ぐるみをはぐ"}, {D_LOOT, "死んだやつの持ち物をもらう", nullptr}, {D_GOUGE, "{o}の目をねらう", "目をねらう"}, {D_HUMILIATE, "{o}に恥をかかせる/1", "恥をかかせる/1"}, {D_FREE, "{o}を助け出す", "仲間を助け出す"}, {D_APPEAL, "人間にうったえる/1", nullptr}, {D_BOARD, "箱に乗りこむ", nullptr}, {D_HUG, "{o}を抱きしめる/1", "抱きしめる/1"}, {D_ADVENTURE, "冒険に出る/1", nullptr}, {D_ATTEND, "{o}のそばについている/1", "そばについている/1"},
    {D_CHECK, "{o}の様子を見る/1", "様子を見る/1"}, {D_HAUL, "{o}を運ぶ", "運ぶ"}, {D_VOW, "かたきを討つとちかう", nullptr}, {D_CONSOLE, "{o}をはげます", "はげます"}, {D_PUTTY, "ひびをふさぐ", nullptr}, {D_SHOOT, "{o}を撃つ", "撃つ"}, {D_CRAFT, "道具を作る", nullptr}, {D_INVENT, "うまいやり方を考える/1", nullptr}, {D_ASKLEAD, "リーダーに相談する/s", nullptr}, {D_TEACH, "{o}に教える/1", "教える/1"}, {D_WARN, "{o}に危ないと知らせる/1", "危ないと知らせる/1"}, {D_SEEKHAND, "人間のそばに行く", nullptr},
    {D_BALE, "わらを取りに行く", nullptr}, {D_NEST, "寝床をととのえる/1", nullptr}, {D_FEAST, "ごちそうを食う", nullptr}, {D_PEE, "用を足す", nullptr}, {D_HOLDARM, "{o}を押さえる/1", "押さえる/1"}, {D_HAULOFF, "{o}を引きはなす", "引きはなす"}, {D_QUARREL, "{o}と言い合う", "言い合う"}, {D_GRAPPLE, "{o}と取っ組み合う", "取っ組み合う"}, {D_DIG, "穴を掘る", nullptr}, {D_SLIP, "こっそり抜け出す", nullptr}, {D_WEB, "クモの巣を取る", nullptr}, {D_SWINDLE, "{o}とうまい取り引きをする/s", "うまい取り引きをする/s"}, {D_BODY, "死体をかたづける/1", nullptr},
    {D_MAKE, "道具を作る", nullptr}, {D_COURT, "みんなでさばきを開く", nullptr}, {D_RETURN, "家に帰る", nullptr}, {D_WARM, "ヒーターで温まる", nullptr}, {D_CHERISH, "{o}といっしょにいる/1", "大事なやつといっしょにいる/1"}, {D_RECLAIM, "{o}を取り返す", "取り返す"}, {D_KEEP, "形見を手入れする/s", nullptr}, {D_DEFEND, "{o}を守る", "仲間を守る"}, {D_SERVER, "光る箱を調べる/1", nullptr}, {D_JOURNEY, "遠くまで行く", nullptr}, {D_COUNCIL, "話し合いに出る/1", nullptr}, {D_BEGHOME, "家に入れてもらう", nullptr},
    {D_FEND, "けものを追いはらう", nullptr}, {D_RAID, "工場に乗りこむ", nullptr}, {D_SAVE, "仲間を助け出す", nullptr}, {D_GO, "あっちへ行く", nullptr}, {D_ASK, "{o}にわけを聞く", "わけを聞く"}, {D_EYE, "{o}の様子をうかがう", "様子をうかがう"}, {D_KEEPOFF, "{o}から離れておく", "離れておく"}, {D_CALL, "だれか呼ぶ", nullptr},
};
// What one proposes, and the things one asks for: in the order of says::Propose and says::AskItem.
constexpr Does PLANS[] = {
    {D_STROLL, "歩く", nullptr}, {D_EXPLORE, "探検する/s", nullptr}, {D_WANDER, "上に、のぼる", nullptr}, {D_EAT, "カスを食いに行く", nullptr}, {D_SLEEP, "昼寝する/s", nullptr}, {D_PLAY, "遊ぶ", nullptr}, {D_HIDE, "隠れる/1", nullptr}, {D_ESCAPE, "ここを抜け出す", nullptr}, {D_FIGHT, "{o}を、やっつける/1", "あいつを、やっつける/1"},
    {D_ROB, "{o}のカスを、いただく", "あいつのカスを、いただく"}, {D_FREE, "{o}を、助ける/1", "あいつを、助ける/1"}, {D_BOARD, "箱に乗りこむ", nullptr}, {D_BEG, "人間に頼む", nullptr}, {D_SHARE, "カスを分け合う", nullptr}, {D_WATCH, "交代で見はる", nullptr}, {D_RALLY, "手を組む", nullptr}, {D_WALL, "扉を調べる/1", nullptr}, {D_NURSE, "傷を手当てする/s", nullptr}};
constexpr const char* GOODS[] = {"白いカス", "黒いカス", "あのボール", "あの積み木", "あの針", "あの刃物", "布きれ", "練り消し", "シャーペンの芯", "その場所"};
W with(const char* t, const W& who) { W s = t; if (const size_t i = s.find("{o}"); i != W::npos) s.replace(i, 3, who); return s; }
constexpr int PLACES_N = int(std::size(PLACES));
}  // namespace

// The one it is talking about, in its mouth: his number if it knows it, "you" if it is the one it is talking to.
W Stage::named(const Actor& a, int id, const Actor* to, int way) const {
    const Way w = Way(way);
    if (id == a.e.id) return phrase::self(w);
    if (to && id == to->e.id) return phrase::you(w, bond(a, id));
    if (id < 0) return "人間";
    if (W n = calls(a, id); !n.empty()) return n;
    // it does not know his number: whoever stands there is pointed at, of anybody else it says what it remembers him by
    const Actor* o = find(id);
    if (o && !(o->place == a.place && seen(a, shoulder(*o)))) {
        const W one = w == phrase::GENTLE ? "方" : w == phrase::WEEPER ? "子" : "やつ";
        const Relation* r = a.e.mind.knows(id);
        if (r && r->respect > 0.6f && o->gang == a.gang && a.gang >= 0) return "あの、えらい" + one;
        if (const Thing* t = o->item >= 0 ? const_cast<Stage*>(this)->thing(o->item) : nullptr; t && t->sharp()) return "刃物を持ってる" + one;
        if (o->e.naked()) return "はだかの" + one;
        if (o->e.old()) return "あの、年取った" + one;
        if (o->e.openWounds() > 1) return "けがをしてる" + one;
        if (r && r->fear > 0.45f) return "あの、こわい" + one;
        if (r && r->like > 0.35f) return "あの、いい" + one;
    }
    return w == phrase::GENTLE ? "あの方" : w == phrase::WEEPER ? "あの子" : "あいつ";
}
// Has it just said the same to the same one?
bool Stage::twice(const Actor& a, int to, const Line& l) const {
    const uint32_t key = uint32_t(int(l.move) * 4096 + l.arg);
    for (size_t i = a.voiced.size(), n = 0; i-- > 0 && n < 12 && a.voiced[i].to == to; n++) if (a.voiced[i].what == key) return true;
    return false;
}
// A memory as a sentence without its end: "ゆうべ、えさ場で、ロクにカスを取られた". told: what of it has been said, bits 1 where, 2 when.
bool Stage::recounts(const Actor& a, const Trace& t, const Actor* to, int way, bool when, bool where, W& head, Said& s) const {
    const Act_* x = actOf(t.what);
    const Fate* f = fateOf(t.what);
    if (!x && !f) return false;
    head.clear();
    if (when) head += phrase::ago(t.at, now()) + "、";
    if (where && t.place != Trace::DARK && int(t.place & 31) < PLACES_N && (t.place & 31) > 0) head += W(PLACES[t.place & 31]) + "で、";
    const bool mine = t.src == Trace::Own && (t.whom < 0 || t.whom == a.e.id);
    s = {};
    s.past = true;
    if (f && (!x || (t.what == S_CHUTE_DROP && t.who < 0 && !mine))) {                 // it happened to somebody, and nobody did it
        const bool other = t.what == S_SEE_DEATH || t.what == S_FRIEND_DEAD || t.what == S_FRIEND_DYING;
        const int whose = other ? (t.who >= 0 ? t.who : t.whom) : mine ? a.e.id : t.whom >= 0 ? t.whom : t.who;
        if (!mine || other) head += (whose >= 0 ? named(a, whose, to, way) : W("だれか")) + "が、";
        if (W(f->verb).ends_with("/x")) s.v = {"選ばれる", '1'}, s.no = true; else s.v = phrase::verb(f->verb);
        return true;
    }
    const W who = t.who == -1 ? (t.src == Trace::Own || t.place / 32 != PIT ? W("人間") : W("だれか")) : t.who < -1 ? W("だれか") : named(a, t.who, to, way);
    const phrase::Verb v = phrase::verb(x->verb);
    const W obj = x->obj;
    if (t.who == a.e.id) {                                                               // its own doing
        const W whom = t.whom >= 0 ? named(a, t.whom, to, way) : W("だれか");
        head += whom + (x->together ? "と" : obj.empty() ? "を" : "の" + obj + "を"), s.v = v;
    } else if (mine) {                                                                   // it was done to itself
        if (x->together) head += who + "と、", s.v = v;
        else if (x->good) head += who + "が、" + (obj.empty() ? "" : obj + "を"), s.v = phrase::given(v);
        else head += who + "に、" + (obj.empty() ? "" : obj + "を"), s.v = phrase::passive(v);
    } else {                                                                             // it looked on, or heard of it
        const W whom = t.whom >= 0 ? named(a, t.whom, to, way) : W("だれか");
        head += who + "が、" + whom + (x->together ? "と" : obj.empty() ? "を" : "の" + obj + "を"), s.v = v;
    }
    return true;
}
// What it is up to, as something one does.
bool Stage::deedWords(const Actor& a, will::Deed d, int who, const Actor* to, int way, W& head, Said& s) const {
    for (const Does& k : DOES) if (k.d == d) {
        const bool some = who >= 0 && who != a.e.id;
        const W t = some || !k.alone ? with(k.verb, some ? named(a, who, to, way) : W("だれか")) : W(k.alone);
        head.clear(), s = {phrase::verb(t)};
        return true;
    }
    return false;
}
// The memory that speaks loudest for or against somebody (-1: the human); good: which of the two is looked for.
const Trace* Stage::evidence(const Actor& a, int who, bool good, float days) const {
    const Trace* best = nullptr;
    float top = 25;
    const auto& log = a.e.mind.annals.log;
    const size_t n = log.size(), from = n > 4000 ? n - 4000 : 0;
    for (size_t i = n; i-- > from;) {
        const Trace& t = log[i];
        const Act_* x = actOf(t.what);
        if (!x || t.who != who || x->good != good || (t.valence > 0) != good || x->together) continue;
        const float age = float(now() - std::min(t.at, now())) / 1000;
        if (days > 0 && age > days) continue;
        const float w = float(t.weight) * (t.src == Trace::Own ? 1.f : t.src == Trace::Saw ? 0.8f : 0.5f) / (1 + 0.12f * age);
        if (w > top) top = w, best = &t;
    }
    return best;
}

// The words for a line, made from what it is really about. Empty: the plain sentence of the script says all there is to say.
// says: what the other one now knows without having to ask: 1 where 2 when 4 from whom.
W Stage::compose(Actor& a, const Actor* to, const Convo* c, const Line& l, int way, int& says_) {
    Mind& m = a.e.mind;
    if (!own_.empty()) return std::exchange(own_, {});                               // it knows already what it wants to say
    if (l.move == Move::Intro && l.arg >= int(says::Intro::DreamBox) && l.arg <= int(says::Intro::DreamFight)) if (const will::Yearning* y = a.will.wishing()) return yearnWords(a, *y, to, way, uint32_t(m.why.turn(1 << 16)));
    const Way w = Way(way);
    says_ = 0;
    const uint32_t dice = uint32_t(a.e.id) * 7919u + a.take * 104729u + uint32_t(int(l.move) * 31 + l.arg);
    W head, open;
    Said s;
    if (l.link >= 0) open = words(piece(a, Move::Link, l.link, way));
    const bool full = m.why.due(0.45f + 0.4f * m.trait[TALKATIVE]);                       // says when and where of its own accord
    switch (l.move) {
        case Move::Past: case Move::Theirs: {
            if (!c || c->teller != a.e.id || !recounts(a, c->telling, to, way, full, m.why.due(0.6f), head, s)) return {};
            const Trace& t = c->telling;
            if (full) says_ |= 2;
            if (t.place != Trace::DARK && head.find("で、") != W::npos) says_ |= 1;
            if (t.src == Trace::Told) {
                const bool source = t.from >= 0 && t.from != a.e.id && (!to || t.from != to->e.id) && m.why.due(0.5f);
                if (source) says_ |= 4;
                return open + (source ? named(a, t.from, to, way) + "から聞いたんだけど、" : W()) + head + phrase::close(s, Turn::HEARD, w, dice);
            }
            W out = open + head + phrase::close(s, Turn::TELL, w, dice);
            if (t.times > 2 && t.who >= 0 && m.why.due(0.6f)) out += w == phrase::GENTLE ? "一度だけじゃ、ないんです。" : w == phrase::WEEPER ? "何回もなの……。" : "それも、一回や二回じゃない。";
            return out;
        }
        case Move::PastAt: {
            if (!c || c->telling.place == Trace::DARK || int(c->telling.place & 31) != l.arg || l.arg >= PLACES_N) return {};
            const W when = c->asked & 1 ? W() : phrase::ago(c->telling.at, now()) + "、";
            if (!when.empty()) says_ |= 2;
            return open + when + PLACES[l.arg] + "で" + (w == phrase::GENTLE ? "のことです。" : w == phrase::WEEPER ? "だった……。" : w == phrase::TOUGH ? "だ。" : "だったよ。");
        }
        case Move::When: {
            const uint32_t at = !c ? 0 : c->teller >= 0 ? c->telling.at : c->tiding.weight > 0 ? c->tiding.at : 0;
            if (!at) return {};
            s.v = {phrase::ago(at, now()) + (m.why.due(0.4f) ? "のこと" : ""), 'n'};
            return open + phrase::close(s, Turn::TELL, w, dice);
        }
        case Move::Tide: case Move::Told: case Move::Echo: {
            const life::Tiding* t = l.whom >= 0 || l.about >= 0 ? knownTiding(a, l.arg, l.whom >= 0 ? l.whom : l.about, 400) : nullptr;
            if (!t && c && c->tiding.what == l.arg) t = &c->tiding;
            const W fact = says::EVENTS[l.arg].fact;
            const bool own = says::EVENTS[l.arg].own;
            const int about = l.about >= 0 ? l.about : l.whom;
            W subject = own && about >= 0 && about != a.e.id ? named(a, about, to, way) + "が、" : W();
            const W end = l.move == Move::Echo ? (w == phrase::GENTLE ? "んですか？" : w == phrase::WEEPER ? "の……？" : w == phrase::TOUGH ? "だと？" : w == phrase::CHEEKY ? "の？マジで？" : "のか？") : W();
            if (l.move == Move::Echo) return open + subject + fact + end;
            if (!t) return {};
            const W when = full ? phrase::ago(t->at, now()) + "、" : W();
            const W where = t->spot >= 0 && t->spot < int(life::Spot::Count) && m.why.due(0.6f) ? W(SPOTS[t->spot]) + "で、" : W();
            if (!when.empty()) says_ |= 2;
            if (!where.empty()) says_ |= 1;
            W from;
            if (l.move == Move::Told && t->from >= 0 && t->from != a.e.id && (!to || t->from != to->e.id) && m.why.due(0.45f)) from = named(a, t->from, to, way) + (w == phrase::GENTLE ? "から聞きました。" : w == phrase::WEEPER ? "が言ってた……。" : "から聞いた。"), says_ |= 4;
            static constexpr const char* TELL[5][3] = {{"んだ。", "よ。", "んだよ。"}, {"んだぜ。", "んだよね。", "んだって、ほんとに。"}, {"の……。", "んだ……。", "よ……。"}, {"んだよ。", "ぜ。", "。"}, {"んです。", "んですよ。", "んです。"}};
            static constexpr const char* HEAR[5][3] = {{"らしい。", "んだって。", "らしいよ。"}, {"んだってさ。", "らしいぜ。", "って話だぜ。"}, {"んだって……。", "らしいの……。", "みたい……。"}, {"らしいな。", "って話だ。", "そうだ。"}, {"そうです。", "らしいですよ。", "と聞きました。"}};
            W out = open + when + subject + where + fact + (l.move == Move::Told ? HEAR : TELL)[way][dice % 3] + from;
            if (l.so >= 0) out += words(piece(a, Move::So, l.so, way));
            return out;
        }
        case Move::Source: {
            const Trace* t = c && c->teller == a.e.id ? &c->telling : nullptr;
            const int from = t && t->src == Trace::Told ? t->from : c && c->tiding.hops > 0 ? c->tiding.from : -1;
            if (l.arg == says::Source::Heard && from >= 0) { s.v = {"から聞く", '5'}, s.past = true; return named(a, from, to, way) + phrase::close(s, Turn::TELL, w, dice); }
            if (l.arg == says::Source::Saw && t && t->place != Trace::DARK && int(t->place & 31) < PLACES_N) { s.v = {"この目で見る", '1'}, s.past = true; return W(PLACES[t->place & 31]) + "で、" + phrase::close(s, Turn::TELL, w, dice); }
            return {};
        }
        case Move::News: {                                                               // not only that he is like that, but what he has done
            if (l.about < 0 && (!c || c->person < 0)) return {};
            const int who = l.about >= 0 ? l.about : c->person;
            const bool good = l.arg == says::News::Kind;
            if (!good && l.arg != says::News::Thief && l.arg != says::News::Brute && l.arg != says::News::Cruel && l.arg != says::News::Traitor) return {};
            const Trace* t = evidence(a, who, good, 0);
            if (!t || !recounts(a, *t, to, way, true, false, head, s)) return {};
            W core = words(piece(a, l.move, l.arg, way, true));
            const W he = named(a, who, to, way);
            if (!phrase::name(core, he)) core = he + "は、" + core;
            return open + core + head + phrase::close(s, t->src == Trace::Told ? Turn::HEARD : Turn::TELL, w, dice);
        }
        case Move::View: {
            const int topic = l.arg / 3, how = l.arg % 3;
            if (topic != says::AskView::Human || how == 2) return {};
            const Trace* t = evidence(a, -1, how == 0, 0);
            if (!t || !recounts(a, *t, to, way, true, false, head, s)) return {};
            static constexpr const char* LIKE[5] = {"だから、きらいじゃない。", "だから、けっこう好きだぜ。", "だから……好き……。", "まあ、わるいやつじゃねえ。", "ですから、好きなんです。"};
            static constexpr const char* HATE[5] = {"だから、信用できない。", "だから、大っきらいだ。", "だから……こわい……。", "ゆるせねえよ。", "ですから、信じられません。"};
            return open + head + phrase::close(s, Turn::TELL, w, dice) + (how == 0 ? LIKE : HATE)[way];
        }
        case Move::Thanks: {
            if (!to || (l.arg != says::Thanks::Care && l.arg != says::Thanks::Rescue)) return {};      // the others answer to something that has just been said
            const Trace* t = evidence(a, to->e.id, true, 6);
            const Act_* x = t ? actOf(t->what) : nullptr;
            if (!x || (t->whom >= 0 && t->whom != a.e.id)) return {};
            static constexpr const char* TY[5] = {"ありがとう。", "ありがとな！", "ありがとう……。", "礼を言うぜ。", "ありがとうございました。"};
            return open + phrase::ago(t->at, now()) + "、" + (x->obj[0] ? W(x->obj) + "を" : W()) + phrase::bend(phrase::given(phrase::verb(x->verb)), phrase::TE) + (dice % 2 ? "、本当に" : "、") + TY[way];
        }
        case Move::Accuse: case Move::NoForgive: {
            if (!to) return {};
            const Trace* t = evidence(a, to->e.id, false, 40);
            const Act_* x = t ? actOf(t->what) : nullptr;
            if (!x || (t->whom >= 0 && t->whom != a.e.id)) return {};
            if (l.move == Move::Accuse) {
                const bool fits = (l.arg == says::Accuse::Stole && (t->what == S_ROBBED || t->what == S_BURGLED)) || (l.arg == says::Accuse::Hit && t->what == S_PUNCHED) || (l.arg == says::Accuse::Pushed && t->what == S_PUSHED) || (l.arg == says::Accuse::Tore && (t->what == S_HUMILIATED || t->what == S_SLEEVE_OFF));
                if (!fits) return {};
            }
            const W me = phrase::self(w), did = (x->obj[0] ? me + "の" + x->obj + "を" : me + "を") + phrase::bend(phrase::verb(x->verb), phrase::PAST), when = phrase::ago(t->at, now()) + "、";
            const W where = t->place != Trace::DARK && int(t->place & 31) < PLACES_N && (t->place & 31) > 0 && m.why.due(0.6f) ? W(PLACES[t->place & 31]) + "で、" : W();
            says_ |= 3;
            if (l.move == Move::NoForgive) return when + did + (w == phrase::GENTLE ? "こと、忘れていません。" : w == phrase::WEEPER ? "こと、忘れられないよ……。" : w == phrase::TOUGH ? "こと、死んでも忘れねえぞ。" : "こと、忘れてないからな。");
            return when + where + did + (w == phrase::GENTLE ? "のは、あなたですね。" : w == phrase::WEEPER ? "の、きみだよね……？" : w == phrase::TOUGH ? "のは、てめえだな。" : w == phrase::CHEEKY ? "の、おまえだろ！" : "のは、おまえだろ。");
        }
        case Move::Mourn: {
            const int who = l.about >= 0 ? l.about : l.whom;
            if (who < 0) return {};
            const Trace* died = nullptr;
            for (const Trace& t : m.annals.log) if ((t.what == S_FRIEND_DEAD || t.what == S_SEE_DEATH) && (t.who == who || t.whom == who)) died = &t;
            const Trace* kind = evidence(a, who, true, 0);
            if (kind && m.why.due(0.6f) && recounts(a, *kind, to, way, true, false, head, s)) return open + head + phrase::but(s, w) + (w == phrase::GENTLE ? "もう、いないんですね。" : w == phrase::WEEPER ? "もう、いないんだ……。" : w == phrase::TOUGH ? "もう、いねえんだな。" : "もう、いないんだな。");
            if (died && m.why.due(0.5f)) return open + named(a, who, to, way) + "が死んだのは、" + phrase::ago(died->at, now()) + (w == phrase::GENTLE ? "でした。" : w == phrase::WEEPER ? "だった……。" : "だったな。") + words(piece(a, l.move, l.arg, way, true));
            return {};
        }
        case Move::Doing: {
            const will::Offer o = a.will.busy && a.will.now.deed != D_CHAT && a.will.now.deed != D_GREET ? a.will.now : a.will.chained > 0 ? a.will.chain[0] : will::Offer{};
            if (o.deed == D_REST || !deedWords(a, o.deed, o.who, to, way, head, s)) return {};
            const bool begun = a.will.busy && a.will.now.deed == o.deed;
            if (begun) { s.v = phrase::lasting(s.v); return open + because(a, o, to, way) + head + phrase::close(s, Turn::TELL, w, dice); }
            return open + because(a, o, to, way) + "これから、" + head + (w == phrase::GENTLE ? phrase::plain(s) + "ところです。" : phrase::plain(s) + (w == phrase::WEEPER ? "とこ……。" : w == phrase::TOUGH ? "とこだ。" : "ところだよ。"));
        }
        case Move::State: return feltWords(a, l.arg, to, way, dice);
        // ---- a plan, and what speaks for it or against it
        case Move::Propose: case Move::Urge: case Move::Counter: {
            if (l.arg >= int(std::size(PLANS))) return {};
            const Does& k = PLANS[l.arg];
            const int who = l.about >= 0 ? l.about : c ? c->person : -1;
            will::Offer o;
            o.deed = k.d, o.who = k.alone ? who : -1, o.like = l.arg == says::Propose::Rescue ? 1.f : -1.f;
            const W cause = because(a, o, to, way);
            if (cause.empty() || (l.move != Move::Urge && !m.why.due(0.8f))) return {};
            s.v = phrase::verb(k.alone && who >= 0 ? with(k.verb, named(a, who, to, way)) : W(k.alone ? k.alone : k.verb));
            static constexpr const char* AGAIN[5] = {"そう言わずにさ、", "いいじゃん、", "おねがい……、", "つべこべ言うな、", "そうおっしゃらずに、"};
            static constexpr const char* RATHER[5] = {"それより、", "ってか、それより、", "それより……、", "それよりな、", "それよりも、"};
            return open + (l.move == Move::Urge ? AGAIN[way] : l.move == Move::Counter ? RATHER[way] : "") + cause + (m.why.due(0.5f) ? "いっしょに、" : "") + phrase::close(s, Turn::PROPOSE, w, dice);
        }
        case Move::Decline: case Move::NoTalk: {
            namespace D = says::Decline;
            static constexpr const char* NO[5][2] = {{"やめておく。", "今回はパスだ。"}, {"パス。", "やめとくわ。"}, {"むり……。", "いけない……。"}, {"断る。", "行かねえ。"}, {"遠慮しておきます。", "お断りします。"}};
            static constexpr const char* LATER[5] = {"あとにしてくれ。", "あとでな。", "あとで……。", "あとにしろ。", "あとにしていただけますか。"};
            const W no = l.move == Move::NoTalk ? W(LATER[way]) : W(NO[way][dice % 2]);
            const bool busy = l.move == Move::NoTalk ? l.arg == says::NoTalk::Busy : l.arg == D::Busy;
            if (busy) {
                const will::Offer o = a.will.busy && a.will.now.deed != D_CHAT && a.will.now.deed != D_GREET ? a.will.now : a.will.chained > 0 ? a.will.chain[0] : will::Offer{};
                if (o.deed == D_REST || !deedWords(a, o.deed, o.who, to, way, head, s)) return {};
                if (a.will.busy && a.will.now.deed == o.deed) s.v = phrase::lasting(s.v);
                return open + "いま、" + head + phrase::plain(s) + (w == phrase::GENTLE ? "ところなので、" : w == phrase::WEEPER ? "とこなの……" : w == phrase::TOUGH ? "とこだ。" : "とこなんだ。") + no;
            }
            const bool grudge = l.move == Move::NoTalk ? l.arg == says::NoTalk::Hate : l.arg == D::Dislike || l.arg == D::Distrust;
            if (grudge && to) {                                                           // what that one has done to it
                const Trace* t = evidence(a, to->e.id, false, 0);
                if (!t || !recounts(a, *t, to, way, true, false, head, s)) return {};
                return open + head + phrase::cause(s, w) + (l.move == Move::NoTalk ? (w == phrase::GENTLE ? W("お話しすることは、ありません。") : w == phrase::WEEPER ? W("話したくない……。") : W("おまえと話すことはない。")) : no);
            }
            if (l.arg == D::Hurts || (l.move == Move::NoTalk && l.arg == says::NoTalk::Sad) || l.arg == D::Sad) {
                const W felt = feltWords(a, l.arg == D::Hurts && l.move == Move::Decline ? int(says::State::Pain) : int(says::State::Sad), to, way, dice);
                return felt.empty() ? W() : open + felt + no;
            }
            return {};
        }
        case Move::BreakOff: {                                                           // it goes, and says to what
            if (l.arg != says::BreakOff::Need) return {};
            const will::Offer o = a.will.chained > 0 ? a.will.chain[0] : a.will.busy ? a.will.now : will::Offer{};
            if (o.deed == D_REST || o.deed == D_CHAT || o.deed == D_GREET || o.deed == D_LOOK || !deedWords(a, o.deed, o.who, to, way, head, s)) return {};
            static constexpr const char* GO[5] = {"わるいが、もう行く。", "あ、やべ、行かなきゃ。", "ごめん、もう行くね……。", "話はここまでだ。", "申しわけありません、そろそろ失礼します。"};
            const W cause = because(a, o, to, way);
            if (to && o.who == to->e.id && will::stanceOf(o.deed) == will::Stance::Hostile) return open + cause + head + (w == phrase::GENTLE ? phrase::plain(s) + "ことにします。" : phrase::plain(s) + "。");
            if (to && o.who == to->e.id) return {};
            return open + GO[way] + cause + head + (w == phrase::GENTLE ? phrase::plain(s) + "つもりなので。" : w == phrase::WEEPER ? phrase::plain(s) + "の……。" : w == phrase::TOUGH ? phrase::plain(s) + "。" : phrase::plain(s) + "んだ。");
        }
        // ---- give and take
        case Move::AskItem: {
            if (l.arg >= int(std::size(GOODS))) return {};
            const bool crumb = l.arg < 2, again = to && twice(a, to->e.id, l);
            W cause;
            if (crumb && m.need[N_FOOD] > 0.3f) {
                const Trace* ate = nullptr;
                for (const Trace& t : m.annals.log) if (t.src == Trace::Own && (t.what == S_ATE_WHITE || t.what == S_ATE_BLACK || t.what == S_ATE_MIKAN)) ate = &t;
                if (ate && now() - std::min(ate->at, now()) > 400) cause = phrase::ago(ate->at, now()) + "から、なにも食べて" + (w == phrase::GENTLE ? "いないんです。" : "ないんだ。"); else s.v = phrase::hunger(w), s.past = true, cause = phrase::hungry(w) + phrase::close(s, Turn::TELL, w, dice);
            } else if (l.arg == says::AskItem::Rag && a.e.openWounds() > 0) cause = w == phrase::GENTLE ? "傷をしばりたいんです。" : "傷をしばりたいんだ。";
            else if ((l.arg == says::AskItem::Needle || l.arg == says::AskItem::Blade) && m.show(FEAR) > 0.2f) cause = w == phrase::GENTLE ? "身を守るものが、いるんです。" : "身を守るものが、いるんだ。";
            if (cause.empty() && !again) return {};
            static constexpr const char* PLEASE[5][2] = {{"くれないか。", "分けてくれ。"}, {"くれよ、な？", "ちょっとだけ、ちょうだい。"}, {"くれない……？", "ちょうだい……。"}, {"よこせ。", "分けろよ。"}, {"いただけませんか。", "分けていただけませんか。"}};
            static constexpr const char* STILL[5] = {"どうしても、だめか。", "ほんとに、だめ？", "おねがい……。", "もう一度だけ言うぞ。", "もう一度だけ、お願いします。"};
            return open + (again ? W(STILL[way]) : W()) + cause + GOODS[l.arg] + (l.arg == says::AskItem::Place ? "、" : "を、") + (l.arg == says::AskItem::Place ? (w == phrase::GENTLE ? "ゆずっていただけませんか。" : w == phrase::TOUGH ? "あけろ。" : "ゆずってくれないか。") : PLEASE[way][dice % 2]);
        }
        case Move::Deny: {
            if (l.arg >= int(std::size(GOODS)) || !to) return {};
            static constexpr const char* KEEP[5] = {"渡せない。", "あげないよ。", "あげられない……。", "やるかよ。", "お渡しできません。"};
            if (const Trace* t = evidence(a, to->e.id, false, 0); t && recounts(a, *t, to, way, true, false, head, s)) return open + head + phrase::cause(s, w) + GOODS[l.arg] + (w == phrase::TOUGH ? "なんか、" : "は、") + KEEP[way];
            if (l.arg < 2 && m.need[N_FOOD] > 0.35f) return open + (w == phrase::GENTLE ? "わたしも、おなかがすいているので、" : w == phrase::WEEPER ? "ぼくも、おなかすいてるから……、" : "おれも腹がへってるから、") + GOODS[l.arg] + "は、" + KEEP[way];
            return {};
        }
        // ---- danger, a word given, a word asked for
        case Move::Warn: {
            if (l.about >= 0) {
                const Trace* t = evidence(a, l.about, false, 0);
                if (!t || !recounts(a, *t, to, way, true, false, head, s)) return {};
                static constexpr const char* MIND[5] = {"気をつけろよ。", "まじで気をつけな。", "気をつけて……。", "近づくんじゃねえぞ。", "どうか、お気をつけください。"};
                return open + head + phrase::cause(s, w) + MIND[way];
            }
            static constexpr struct { int warn; Stim s; const char* what; } SEEN[] = {{says::Warn::Hand, S_THROWN, "人間の手"}, {says::Warn::Hand, S_SQUEEZE, "人間の手"}, {says::Warn::Scissors, S_CUT, "ハサミ"}, {says::Warn::Press, S_PRESSED, "つぶす機械"}, {says::Warn::Hole, S_FALL, "落とし穴"}, {says::Warn::Fly, S_FLY_PECK, "ハエ"}, {says::Warn::Gun, S_SHOT, "人間の銃"}, {says::Warn::Board, S_PINNED, "はりつけの板"}, {says::Warn::Knife, S_KNIFE_CUT, "人間のナイフ"}, {says::Warn::Vacuum, S_VACUUM, "吸いこむ機械"}};
            const Trace* t = nullptr;
            const char* what = nullptr;
            for (const auto& k : SEEN) if (k.warn == l.arg) for (const Trace& x : m.annals.log) if (x.what == k.s && x.valence < 0 && (!t || x.weight >= t->weight)) t = &x, what = k.what;
            if (!t || !recounts(a, *t, to, way, true, false, head, s)) return {};
            return open + what + (w == phrase::GENTLE ? "には、気をつけてください。" : w == phrase::WEEPER ? "、気をつけて……。" : "には、気をつけろよ。") + head + phrase::close(s, t->src == Trace::Told ? Turn::HEARD : Turn::TELL, w, dice);
        }
        case Move::Remind: {
            if (!to || l.arg != says::Promise::Pay) return {};
            const Relation* q = m.knows(to->e.id);
            const Trace* t = nullptr;
            for (const Trace& x : m.annals.log) if (x.what == S_PAID && x.who == a.e.id && x.whom == to->e.id) t = &x;
            if (!q || q->owes < 0.15f) return {};
            static constexpr const char* BACK[5] = {"返してくれ。", "返せよな。", "返して……。", "さっさと返せ。", "返していただけますか。"};
            return open + (t ? phrase::ago(t->at, now()) + "貸したカス、" : W("貸したカス、")) + "まだ、返してもらって" + (w == phrase::GENTLE ? "いません。" : "ないぞ。") + BACK[way];
        }
        case Move::Care: {                                                               // it has understood who or what is behind it
            if (!to || !c || c->teller != to->e.id || c->telling.who < -1 || c->telling.valence > 0) return {};
            const Act_* x = actOf(c->telling.what);
            if (!x || x->good || c->telling.who == a.e.id || c->telling.whom == a.e.id) return {};
            const W who = named(a, c->telling.who, to, way), did = who + "に、" + (x->obj[0] ? W(x->obj) + "を" : W()) + phrase::bend(phrase::passive(phrase::verb(x->verb)), phrase::TE);
            static constexpr const char* HARD[5] = {"、つらかったな。", "、そりゃ、きついよな。", "……つらかったね……。", "、よくたえたな。", "、おつらかったでしょう。"};
            return open + did + HARD[way];
        }
        default: return {};
    }
}
// What it lives for, where that comes from and what it means to do about it: "この前、ロクにカスを取られたから、いつか、たくわえを作りたい。まず、ロクと話をつける。"
W Stage::yearnWords(const Actor& a, const will::Yearning& y, const Actor* to, int way, uint32_t dice) const {
    static constexpr const char* AIM[will::DREAMS][2] = {{"", ""}, {"{o}と仲よくなる", "だれかと仲よくなる"}, {"{o}に恩を返す", "恩を返す"}, {"{o}を守る", "守る"}, {"{o}を助け出す", "助け出す"}, {"{o}を見つける/1", "見つける/1"}, {"{o}の分まで生きる/1", "あいつの分まで生きる/1"},
        {"{o}に許してもらう", "許してもらう"}, {"{o}に仕返しする/s", "人間に仕返しする/s"}, {"みんなに認めてもらう", ""}, {"みんなをまとめる/1", ""}, {"自分だけの場所を持つ", ""}, {"たくわえを作る", ""}, {"もっと強くなる", ""}, {"体を治す", ""}, {"ここから出る/1", ""}, {"外の世界を見に行く", ""},
        {"箱に入れてもらう", ""}, {"人間と仲よくなる", ""}, {"いいものを手に入れる/1", ""}, {"けんかをなくす", ""}, {"ここを、きれいにする/s", ""}};
    const Way w = Way(way);
    const char* const* k = AIM[int(y.what)];
    const char* t = y.who >= 0 || !*k[1] ? k[0] : k[1];
    if (!*t) return {};
    W head, cause;
    Said s;
    if (y.why.what && recounts(a, y.why, to, way, true, false, head, s)) cause = head + phrase::cause(s, w);
    else if (y.what == will::Dream::Amends) cause = named(a, y.who, to, way) + "に、" + phrase::cause({phrase::verb("ひどいことをする/s"), true}, w);
    Said goal{phrase::verb(with(t, y.who >= 0 ? named(a, y.who, to, way) : W()))};
    W out = cause + (y.big ? "いつか、かならず、" : dice % 3 ? "いつか、" : "") + phrase::close(goal, Turn::WISH, w, dice);
    if (const will::Means* q = y.plan.due(); q && y.power > 0.2f && dice % 5 < 3) {
        const int who = q->with == will::Means::Him ? y.who : -1;
        if (deedWords(a, will::Deed(q->deed), who, to, way, head, s)) out += (y.tries ? "つぎは、" : "まず、") + head + phrase::close(s, Turn::MEAN, w, dice / 5);
    }
    return out;
}
// What it has made of a bad day, or a good one: "きのう、ロクになぐられたから、もう、ロクには近づかない。"
W Stage::resolveWords(const Actor& a, const will::Insight& k, const Actor* to, int way, uint32_t dice) const {
    using I = will::Insight;
    static constexpr struct { const char* some; const char* none; bool no; } SAY[I::KINDS] = {{"", "", false}, {"もう、{o}には近づく", "もう、人間には近づく", true}, {"{o}を信じる/1", "人間を、もう少し信じる/1", false}, {"これからは、みんなといっしょにいる/1", "", false}, {"これからは、一人でやる", "", false}, {"これからは、やり方を変える/1", "", false},
        {"{o}に、ちゃんと謝る", "ちゃんと謝る", false}, {"もう、あきらめる/1", "", false}, {"もっと、自分を信じる/1", "", false}, {"もう、あそこには近づく", "", true}, {"だれかに、話を聞いてもらう", "", false}};
    const Way w = Way(way);
    const auto& q = SAY[int(k.kind)];
    const char* t = k.who >= 0 || !*q.none ? q.some : q.none;
    if (!*t) return {};
    W head, cause;
    Said s;
    if (k.kind == I::MyFault) cause = phrase::cause({phrase::verb(k.who >= 0 ? "おれが悪い/i" : "悪い/i"), true}, w), cause = cause.starts_with("おれ") ? phrase::self(w) + cause.substr(6) : cause;
    else if (k.why.what && recounts(a, k.why, to, way, true, false, head, s)) cause = head + phrase::cause(s, w);
    if (cause.empty() && k.kind == I::ICan) return {};
    Said does{phrase::verb(with(t, k.who >= 0 ? named(a, k.who, to, way) : W())), false, q.no};
    return cause + phrase::close(does, Turn::MEAN, w, dice);
}
// Why it does that: what it needs, what it feels, or what the other one has done. "腹がへったから、"
W Stage::because(const Actor& a, const will::Offer& o, const Actor* to, int way) const {
    const Mind& m = a.e.mind;
    const Way w = Way(way);
    Said s;
    W head;
    // it is on its way to what it lives for: what that comes from
    if (o.wish > 0.15f) if (const will::Yearning* y = behind(a, o); y && y->why.what && recounts(a, y->why, to, way, true, false, head, s)) return head + phrase::cause(s, w);
    if (o.who >= 0 && o.deed != D_CHAT) {
        const bool good = o.like > 0.05f && will::stanceOf(o.deed) != will::Stance::Hostile;
        if (const Trace* t = evidence(a, o.who, good, 12); t && recounts(a, *t, to, way, true, false, head, s)) return head + phrase::cause(s, w);
        if (const Actor* x = find(o.who); x && !x->e.dead && x->e.openWounds() > 0 && good) return named(a, o.who, to, way) + (w == phrase::GENTLE ? "がけがをしているので、" : "がけがしてるから、");
    }
    const auto since = [&](const char* v, bool past = false, const char* h = "") { Said k{phrase::verb(v)}; k.past = past; return W(h) + phrase::cause(k, w); };
    switch (o.deed) {
        case D_EAT: case D_SEEK: case D_FEAST: case D_EATFLY: case D_BORROW: if (m.need[N_FOOD] > 0.35f) return phrase::hungry(w) + phrase::cause({phrase::hunger(w), true}, w); break;
        case D_REST: case D_SLEEP: case D_PANT: if (m.phys[SLEEPDEBT] > 0.4f) return since("眠い/i"); if (m.phys[FATIGUE] > 0.4f) return since("つかれる/1", true); break;
        case D_WARM: return since("寒い/i");
        case D_GROOM: case D_SCRUB: return since("よごれる/1", true, "体が");
        case D_HIDE: case D_FLEE: case D_RETREAT: case D_KEEPOFF: case D_ESCAPE: case D_SLIP: if (m.show(FEAR) > 0.3f) return since("こわい/i"); break;
        case D_LICKWOUND: case D_DRESS: case D_CHECKUP: if (m.painTotal() > 0.1f) return since("痛む", false, "傷が"); break;
        case D_WANDER: case D_STROLL: case D_EXPLORE: case D_PLAY: case D_ADVENTURE: case D_JOURNEY: if (m.emo[BOREDOM] > 0.3f) return since("たいくつ/n"); if (m.trait[CURIOUS] > 0.6f) return since("気になる", false, "向こうに何があるか"); break;
        case D_SEEKHAND: case D_CHERISH: case D_HUG: if (m.emo[LONELY] > 0.3f) return since("さびしい/i"); break;
        case D_PATROL: case D_WATCH: case D_HOLD: case D_DEFEND: if (m.show(FEAR) > 0.15f || m.belief[B_FAIR] < 0.4f) return since("心配/n"); break;
        default: break;
    }
    return {};
}
// "How are you": what is the matter, and where that comes from.
W Stage::feltWords(Actor& a, int state, const Actor* to, int way, uint32_t dice) {
    namespace Z = says::State;
    Mind& m = a.e.mind;
    const Way w = Way(way);
    const Trace* t = nullptr;
    if (state == Z::Pain || state == Z::Bleeding || state == Z::Angry || state == Z::Sad || state == Z::Scared || state == Z::Great || state == Z::Ashamed) {
        float top = 30;
        const auto& log = m.annals.log;
        for (size_t i = log.size(), n = 0; i-- > 0 && n < 400; n++) {
            const Trace& k = log[i];
            if (float(now() - std::min(k.at, now())) > 2500) break;
            const Act_* x = actOf(k.what);
            const bool body = k.what == S_PUNCHED || k.what == S_STABBED || k.what == S_SHOT || k.what == S_CUT || k.what == S_KNIFE_CUT || k.what == S_TEAR || k.what == S_THROWN || k.what == S_FALL || k.what == S_PINNED || k.what == S_PUSHED;
            if ((!x && k.what != S_FALL) || k.src != Trace::Own || (k.valence > 0) != (state == Z::Great) || ((state == Z::Pain || state == Z::Bleeding) && !body) || (x && x->together)) continue;
            if (state == Z::Ashamed && k.what != S_HUMILIATED && k.what != S_SLEEVE_OFF && k.what != S_MOCKED) continue;
            if (float(k.weight) > top) top = float(k.weight), t = &k;
        }
    }
    W head;
    Said s;
    if (!t || !recounts(a, *t, to, way, true, false, head, s) || !m.why.due(0.75f)) return {};
    const W core = words(piece(a, Move::State, state, way, false));
    if (core.empty()) return {};
    return m.why.due(0.5f) ? core + head + phrase::close(s, Turn::TELL, w, dice) : head + phrase::cause(s, w) + core;
}
