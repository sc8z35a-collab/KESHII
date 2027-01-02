// What the two in a conversation owe each other: a question is answered before anything else is said, a good-bye is a good-bye, and whoever is
// talking says what belongs to that talk and nothing else (REQUIREMENTS 607, 608).
#include "game/stage.h"
#include "audio/words.h"
#include "game/heart.h"

using namespace mind;
using will::stanceOf;
using will::Stance;
using enum will::Deed;
namespace S_ = says::State;
namespace N_ = says::News;
namespace G_ = says::Grasp;
namespace W_ = says::Swap;

// Does that ask for an answer?
bool Stage::asks(const Line& l) {
    if (l.topic != Topic::Count) return false;
    switch (l.move) {
        case Move::AskName: case Move::AskState: case Move::AndYou: case Move::AskPast: case Move::AskSource: case Move::AskWhere: case Move::AskGo: case Move::AskDoing: case Move::AskFelt: case Move::AskThen: case Move::AskView:
        case Move::Propose: case Move::Urge: case Move::Counter: case Move::AskItem: case Move::Trade: case Move::Accuse: case Move::Remind: case Move::IntroAsk: return true;
        case Move::Tale: return l.arg % 8 + 1 < int(says::TALE_LINES[l.arg / 8]);           // the next line of it is somebody's
        case Move::Swap: return l.arg == W_::Offer || (l.arg >= W_::AskOut && l.arg <= W_::AskFood) || l.arg == W_::Price;
        case Move::Grasp: return l.arg == G_::More || l.arg == G_::When || l.arg == G_::Where || l.arg == G_::Who || l.arg == G_::Then;
        case Move::Secret: return l.arg == says::Secret::Can;
        case Move::Invite: return l.arg == says::Invite::Ask || l.arg == says::Invite::WhyJoin || l.arg == says::Invite::CanDo;
        default: return false;
    }
}
// Is that an answer to it, be it only that there will be none?
bool Stage::answers(const Line& q, const Line& l) {
    if (l.topic != Topic::Count) return q.move == Move::Accuse || q.move == Move::Remind || q.move == Move::AskItem || (q.move == Move::Swap && l.topic == Topic::CommWhen);
    if (l.move == Move::NoTalk || l.move == Move::WontTell) return true;
    switch (q.move) {
        case Move::AskName: return l.move == Move::MyName;
        case Move::AskState: case Move::AndYou: return l.move == Move::State || l.move == Move::Pain;
        case Move::AskPast: return l.move == Move::Past || l.move == Move::When || l.move == Move::PastAt || l.move == Move::DontKnow;
        case Move::AskThen: return l.move == Move::PastEnd || l.move == Move::DontKnow;
        case Move::AskFelt: return l.move == Move::PastFelt;
        case Move::AskSource: return l.move == Move::Source;
        case Move::AskWhere: return l.move == Move::Where || l.move == Move::DontKnow;
        case Move::AskGo: return l.move == Move::Going;
        case Move::AskDoing: return l.move == Move::Doing;
        case Move::AskView: return l.move == Move::View;
        case Move::Propose: case Move::Urge: case Move::Counter: return l.move == Move::Agree || l.move == Move::Decline || l.move == Move::Counter;
        case Move::AskItem: return l.move == Move::Give || l.move == Move::Deny || l.move == Move::Lack || l.move == Move::Trade;
        case Move::Trade: return l.move == Move::Deal || l.move == Move::NoDeal || l.move == Move::Lack;
        case Move::Accuse: return l.move == Move::Admit || l.move == Move::Excuse || l.move == Move::Blame || l.move == Move::DenyIt;
        case Move::Remind: return l.move == Move::PaidBack || l.move == Move::NotYet || l.move == Move::Promise;
        case Move::IntroAsk: return l.move == Move::Intro;
        case Move::Tale: return l.move == Move::Tale && l.arg == q.arg + 1;
        case Move::Swap: return l.move == Move::Swap || l.move == Move::Tide || l.move == Move::Told;
        case Move::Grasp: return l.move == Move::Tide || l.move == Move::Told || l.move == Move::When || l.move == Move::DontKnow || l.move == Move::So || l.move == Move::Swap;
        case Move::Secret: return l.move == Move::SecretBack;
        case Move::Invite: return l.move == Move::InviteBack;
        default: return true;
    }
}
// It has nothing to say to that, or not to him, or not now: that is an answer as well.
Line Stage::owed(Actor& me, const Actor& you, const Line& q) {
    using heart::Feel;
    const Mind& m = me.e.mind;
    const Relation* r = m.knows(you.e.id);
    const bool cold = r && r->like < -0.35f;
    const Feel f = me.heart.feel;
    const bool hot = f == Feel::Angry || f == Feel::Spite, low = f == Feel::Grief || f == Feel::Numb, fear = f == Feel::Afraid;
    switch (q.move) {
        case Move::Propose: case Move::Urge: case Move::Counter: return instead(me, Move::Decline);
        case Move::AskState: case Move::AndYou: return {Move::State, S_::Private};
        case Move::AskItem: return {has(me, q.arg) ? Move::Deny : Move::Lack, q.arg};
        case Move::Trade: return {Move::NoDeal};
        case Move::Accuse: return {Move::DenyIt, q.arg};
        case Move::Remind: return {Move::NotYet};
        case Move::Tale: { const Line x{Move::Tale, q.arg + 1}; if (!hot && !low && !fear && sayable(me, x)) return x; break; }
        case Move::Swap: if (!hot && !low) return {Move::Swap, q.arg == W_::Offer || q.arg == W_::Price ? int(W_::Refuse) : int(W_::Nothing)}; break;
        case Move::Grasp: if (!hot) return {Move::DontKnow, q.arg == G_::Where ? int(says::DontKnow::Where) : q.arg == G_::Who ? int(says::DontKnow::Who) : int(says::DontKnow::What)}; break;
        case Move::Secret: return {Move::SecretBack, says::SecretBack::Refuse};
        case Move::Invite: return {Move::InviteBack, says::InviteBack::Think};
        case Move::AskWhere: if (!cold && !hot && !low) return {Move::DontKnow, says::DontKnow::Where}; break;
        case Move::AskPast: case Move::AskThen: if (!cold && !hot && !low) return {Move::DontKnow, says::DontKnow::What}; break;
        default: break;
    }
    if (low) return {Move::NoTalk, says::NoTalk::Sad};
    if (fear) return {Move::NoTalk, says::NoTalk::Scared};
    if (hot) return {Move::NoTalk, cold ? says::NoTalk::Hate : says::NoTalk::Angry};
    return {Move::WontTell, says::WontTell::Ask};
}
// What it is going to say in this turn, put in order: first the answer it owes, and after a question of its own not another word.
void Stage::settle(Convo& c, Actor& me, Actor& you) {
    if (!c.n || c.at) return;
    if (c.query.move != Move::Count && c.asker == you.e.id) {
        int at = -1;
        for (int i = 0; i < c.n && at < 0; i++) if (answers(c.query, c.line[i])) at = i;
        const Move first = c.line[0].move;
        // a good-bye in anger, or because something is coming, says enough
        const bool flat_out = (first == Move::BreakOff && c.line[0].arg != says::BreakOff::Need) || (first == Move::Bye && c.line[0].arg >= says::Bye::Cold);
        const bool first_you = c.query.move == Move::AskName && first == Move::AskName && !(c.named & 1 << c.side(you.e.id));        // "and who are you?": but then it says it
        if (first_you) { c.due |= 1 << c.side(me.e.id); }
        else if (at < 0 && !flat_out) {
            for (int i = std::min(c.n, 3); i > 0; i--) c.line[i] = c.line[i - 1];
            c.line[0] = owed(me, you, c.query), c.n = std::min(c.n + 1, 4), c.answering = 1, minded_++;
            if (c.line[0].move == Move::NoTalk) c.n = 1, c.bye = true;
        } else if (at > 0) {
            const Line l = c.line[at];
            // a sound of surprise may come before it, and what it calls out about it; nothing else
            int to = 0;
            while (to < at && ((c.line[to].move == Move::Aizuchi && c.line[to].arg == says::Aizuchi::Wow) || c.line[to].move == Move::Echo)) to++;
            for (int i = at; i > to; i--) c.line[i] = c.line[i - 1];
            c.line[to] = l, c.answering = to + 1;
        } else if (at == 0) c.answering = 1;
        c.reply = c.query, c.query = {};
    }
    // its own name, if it has been asked for it and has asked back first
    if (c.due >> c.side(me.e.id) & 1 && c.named >> c.side(you.e.id) & 1) {
        c.due &= ~(1 << c.side(me.e.id));
        if (!(c.named >> c.side(me.e.id) & 1) && c.line[0].move != Move::MyName) { for (int i = std::min(c.n, 3); i > 0; i--) c.line[i] = c.line[i - 1]; c.line[0] = {Move::MyName, 0, me.e.id}, c.n = std::min(c.n + 1, 4); }
    }
    for (int i = 0; i + 1 < c.n; i++) if (asks(c.line[i])) { c.n = i + 1; break; }
    // it thanks him once, not at every turn
    const int side = c.side(me.e.id);
    for (int i = 0; i < c.n; i++) if (c.line[i].move == Move::Thanks) {
        const int bit = 1 << (c.line[i].arg + 8 * side);
        if (!(c.thanked & bit)) { c.thanked |= bit; continue; }
        if (c.n == 1) { c.line[0] = {Move::Aizuchi, says::Aizuchi::Listen}; continue; }
        for (int k = i; k + 1 < c.n; k++) c.line[k] = c.line[k + 1];
        c.n--, i--;
    }
}
// One throat, one thing at a time. What cannot wait is shouted, and then that conversation is over.
bool Stage::mouth(Actor& a, int to, float force, int rank) {
    if (voicing_ == a.e.id) return true;
    const bool shout = force > 0.75f || rank >= 2;
    if (to >= 0 && !shout && a.excused && a.refusedBy == to) return false;                   // it has said good-bye to that one
    if (a.talking < 0) return true;
    if (!shout) { gagged_++; return false; }
    aside(a);
    return true;
}
// What a sentence is about, as far as one thing said reminds of another; 0: of nothing in particular.
int Stage::matter(const Line& l) {
    enum { None, Food, Beasts, Human, Dead, Away, Toys, Hurts, Theft, Blades };
    if (l.topic != Topic::Count) return None;
    switch (l.move) {
        case Move::AskItem: case Move::Give: case Move::Deny: case Move::Trade: case Move::Lack: { namespace G = says::AskItem; return l.arg <= G::Black ? Food : l.arg == G::Ball || l.arg == G::Block ? Toys : l.arg == G::Needle || l.arg == G::Blade ? Blades : None; }
        case Move::AskWhere: { namespace W = says::AskWhere; return l.arg == W::Food ? Food : l.arg == W::Toy ? Toys : l.arg == W::Blade ? Blades : l.arg == W::Exit ? Away : None; }
        case Move::Swap: return l.arg == W_::AskFood ? Food : l.arg == W_::AskOut ? Away : None;
        case Move::Propose: { namespace P = says::Propose; return l.arg == P::Eat || l.arg == P::Share ? Food : l.arg == P::Play ? Toys : l.arg == P::Escape || l.arg == P::Door || l.arg == P::Explore ? Away : l.arg == P::Beg ? Human : l.arg == P::Dress ? Hurts : l.arg == P::Rob ? Theft : None; }
        case Move::State: return l.arg == S_::Hungry ? Food : l.arg == S_::Pain || l.arg == S_::Bleeding || l.arg == S_::Sick ? Hurts : None;
        case Move::News: return l.arg == N_::Thief ? Theft : l.arg == N_::Armed ? Blades : l.arg == N_::Weak || l.arg == N_::Hurt || l.arg == N_::Sick ? Hurts : l.arg == N_::Gone || l.arg == N_::Dying ? Dead : None;
        case Move::AskView: case Move::View: { namespace V = says::AskView; switch (l.move == Move::View ? l.arg / 3 : l.arg) { case V::Human: return Human; case V::Food: return Food; case V::Fly: return Beasts; case V::Scissors: return Blades; case V::Death: return Dead; default: return None; } }
        case Move::OfHuman: return Human;
        case Move::Mourn: return Dead;
        case Move::Warn: { namespace W = says::Warn; return l.arg == W::Hand || l.arg == W::Board ? Human : l.arg == W::Fly ? Beasts : l.arg == W::Scissors || l.arg == W::Knife || l.arg == W::Armed ? Blades : l.arg == W::Thief ? Theft : None; }
        case Move::Tide: case Move::Told: {
            namespace T = says::Tide;
            if (l.arg <= T::Repelled) return Beasts;
            if (l.arg >= T::HFed && l.arg <= T::HSpared) return Human;
            if (l.arg == T::CrumbFound || l.arg == T::ServerFull || l.arg == T::AteWell || l.arg == T::Starved) return Food;
            if (l.arg == T::Died || l.arg == T::HKilled || l.arg == T::FoundDead || l.arg == T::Pressed) return Dead;
            if (l.arg == T::Toy) return Toys;
            if (l.arg == T::Robbed) return Theft;
            if (l.arg == T::Blade) return Blades;
            if (l.arg == T::Hurt || l.arg == T::Fell || l.arg == T::Fight) return Hurts;
            return None;
        }
        default: return None;
    }
}
// Good or bad to hear: 'h' glad, 's' sad, 'f' frightening, 'e' bad, 'n' neither.
char Stage::toneOf(const Line& l) {
    if (l.topic != Topic::Count) return 'n';
    if (l.move >= says::WORD_FIRST && l.move < Move::Count) return says::WORDS[says::BASE[int(l.move)] + l.arg - says::BASE[int(says::WORD_FIRST)]].tone;
    switch (l.move) {
        case Move::News: return l.arg <= N_::Armed ? 'e' : l.arg <= N_::Couple ? 'h' : 's';
        case Move::Warn: return 'f';
        case Move::Past: case Move::Theirs: return 'n';
        case Move::AskState: return l.arg ? 's' : 'n';
        case Move::Accuse: case Move::Tease: return 'a';
        case Move::Praise: return 'h';
        case Move::State: return l.arg == S_::Great || l.arg == S_::High ? 'h' : l.arg == S_::Fine ? 'n' : 's';
        default: return 'n';
    }
}
