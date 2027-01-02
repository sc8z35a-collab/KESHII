// Written by tools/state/gen.py: every field of everything the game consists of. Do not edit.
#pragma once
constexpr uint32_t STATE_KEY = 0x8a99a57cu;
namespace state {
#define F(T, f) if constexpr (A::named) a.name(#T "." #f); a(v.f);
template <class A> void io(A& a, Heads& v);
template <class A> void io(A& a, vec3& v);
template <class A> void io(A& a, mind::Memory& v);
template <class A> void io(A& a, mind::Trace& v);
template <class A> void io(A& a, mind::Regard& v);
template <class A> void io(A& a, mind::Annals& v);
template <class A> void io(A& a, mind::Trust& v);
template <class A> void io(A& a, mind::Relation& v);
template <class A> void io(A& a, mind::Event& v);
template <class A> void io(A& a, mind::Traffic::Episode& v);
template <class A> void io(A& a, mind::Traffic& v);
template <class A> void io(A& a, Rng& v);
template <class A> void io(A& a, Reason::Mood& v);
template <class A> void io(A& a, Reason::Cell& v);
template <class A> void io(A& a, Reason::Tried& v);
template <class A> void io(A& a, Reason& v);
template <class A> void io(A& a, mind::Ordeal& v);
template <class A> void io(A& a, mind::Context& v);
template <class A> void io(A& a, mind::Mind& v);
template <class A> void io(A& a, vec4& v);
template <class A> void io(A& a, Look& v);
template <class A> void io(A& a, Wound& v);
template <class A> void io(A& a, Nick& v);
template <class A> void io(A& a, Hole& v);
template <class A> void io(A& a, Limb& v);
template <class A> void io(A& a, Eye& v);
template <class A> void io(A& a, Band& v);
template <class A> void io(A& a, Dent& v);
template <class A> void io(A& a, Gash& v);
template <class A> void io(A& a, Toll& v);
template <class A> void io(A& a, plague::Health& v);
template <class A> void io(A& a, Sleeve& v);
template <class A> void io(A& a, anat::Body& v);
template <class A> void io(A& a, Eraser& v);
template <class A> void io(A& a, vec2& v);
template <class A> void io(A& a, FaceGpu& v);
template <class A> void io(A& a, body::HandPose& v);
template <class A> void io(A& a, Mouth& v);
template <class A> void io(A& a, Anim& v);
template <class A> void io(A& a, Glimpse& v);
template <class A> void io(A& a, Reads& v);
template <class A> void io(A& a, Actor::Gasp& v);
template <class A> void io(A& a, Ways::Choice& v);
template <class A> void io(A& a, Ways::Smear& v);
template <class A> void io(A& a, Ways::Bears& v);
template <class A> void io(A& a, Ways::Custom& v);
template <class A> void io(A& a, Ways::Regret& v);
template <class A> void io(A& a, Ways& v);
template <class A> void io(A& a, heart::Heart& v);
template <class A> void io(A& a, Actor::Voiced& v);
template <class A> void io(A& a, life::Tiding& v);
template <class A> void io(A& a, Order& v);
template <class A> void io(A& a, Actor::Was& v);
template <class A> void io(A& a, Actor::Told& v);
template <class A> void io(A& a, will::Plan& v);
template <class A> void io(A& a, will::Yearning& v);
template <class A> void io(A& a, will::Insight& v);
template <class A> void io(A& a, will::Errand& v);
template <class A> void io(A& a, will::Wants& v);
template <class A> void io(A& a, will::Lesson& v);
template <class A> void io(A& a, will::Skill& v);
template <class A> void io(A& a, will::Offer& v);
template <class A> void io(A& a, will::Will& v);
template <class A> void io(A& a, quat& v);
template <class A> void io(A& a, Guide& v);
template <class A> void io(A& a, Gait& v);
template <class A> void io(A& a, Loss& v);
template <class A> void io(A& a, Turf& v);
template <class A> void io(A& a, Ken& v);
template <class A> void io(A& a, Pact& v);
template <class A> void io(A& a, Actor::Blow& v);
template <class A> void io(A& a, Moment::Cast& v);
template <class A> void io(A& a, Moment& v);
template <class A> void io(A& a, Portrait& v);
template <class A> void io(A& a, Actor::Still& v);
template <class A> void io(A& a, Actor::Stir& v);
template <class A> void io(A& a, Actor::Path& v);
template <class A> void io(A& a, Actor::Did& v);
template <class A> void io(A& a, Actor::Sight& v);
template <class A> void io(A& a, Actor::Been& v);
template <class A> void io(A& a, Actor::Spoke& v);
template <class A> void io(A& a, Actor::Mouthed& v);
template <class A> void io(A& a, Tale& v);
template <class A> void io(A& a, Actor::Spin& v);
template <class A> void io(A& a, Actor::Lost& v);
template <class A> void io(A& a, Actor::Fetch& v);
template <class A> void io(A& a, Actor::Rescue& v);
template <class A> void io(A& a, Actor::Agony& v);
template <class A> void io(A& a, Actor::Bare& v);
template <class A> void io(A& a, Oath& v);
template <class A> void io(A& a, life::Squalor& v);
template <class A> void io(A& a, life::Dear& v);
template <class A> void io(A& a, life::Keep& v);
template <class A> void io(A& a, life::Known& v);
template <class A> void io(A& a, life::Atlas& v);
template <class A> void io(A& a, life::Aims& v);
template <class A> void io(A& a, life::Tour& v);
template <class A> void io(A& a, Severed& v);
template <class A> void io(A& a, Bit& v);
template <class A> void io(A& a, Loose& v);
template <class A> void io(A& a, EraserGpu& v);
template <class A> void io(A& a, ArmGpu& v);
template <class A> void io(A& a, Actor& v);
template <class A> void io(A& a, Parcel& v);
template <class A> void io(A& a, Tally& v);
template <class A> void io(A& a, Carton& v);
template <class A> void io(A& a, Career& v);
template <class A> void io(A& a, Abroad& v);
template <class A> void io(A& a, Listing& v);
template <class A> void io(A& a, Note& v);
template <class A> void io(A& a, Viewpoint& v);
template <class A> void io(A& a, Fly& v);
template <class A> void io(A& a, Crumbs& v);
template <class A> void io(A& a, Thing& v);
template <class A> void io(A& a, Cage& v);
template <class A> void io(A& a, Feeder& v);
template <class A> void io(A& a, Ladder& v);
template <class A> void io(A& a, TankPlan& v);
template <class A> void io(A& a, phys::Body& v);
template <class A> void io(A& a, mat3& v);
template <class A> void io(A& a, phys::Static& v);
template <class A> void io(A& a, phys::Hit& v);
template <class A> void io(A& a, phys::World::Touch& v);
template <class A> void io(A& a, phys::World::Contact& v);
template <class A> void io(A& a, phys::World::Manifold& v);
template <class A> void io(A& a, phys::World& v);
template <class A> void io(A& a, Drop& v);
template <class A> void io(A& a, Puff& v);
template <class A> void io(A& a, Patch& v);
template <class A> void io(A& a, Splat& v);
template <class A> void io(A& a, Lay& v);
template <class A> void io(A& a, Fluids::Landing& v);
template <class A> void io(A& a, Fluids::Spot& v);
template <class A> void io(A& a, Fluids::Rill& v);
template <class A> void io(A& a, Fluids::Streak& v);
template <class A> void io(A& a, Fluids::Pool& v);
template <class A> void io(A& a, Fluids::Trace& v);
template <class A> void io(A& a, Fluids& v);
template <class A> void io(A& a, Misdeed& v);
template <class A> void io(A& a, Happening& v);
template <class A> void io(A& a, Stage::Whiff& v);
template <class A> void io(A& a, life::Wet& v);
template <class A> void io(A& a, Stage::Dreams& v);
template <class A> void io(A& a, life::Board::Voice& v);
template <class A> void io(A& a, life::Board::Task& v);
template <class A> void io(A& a, life::Board& v);
template <class A> void io(A& a, Council& v);
template <class A> void io(A& a, Parley& v);
template <class A> void io(A& a, life::Commune::Mate& v);
template <class A> void io(A& a, life::Minutes& v);
template <class A> void io(A& a, life::War::Man& v);
template <class A> void io(A& a, life::War& v);
template <class A> void io(A& a, life::Commune& v);
template <class A> void io(A& a, Car& v);
template <class A> void io(A& a, stride::Foot& v);
template <class A> void io(A& a, stride::Walk& v);
template <class A> void io(A& a, Folk& v);
template <class A> void io(A& a, Mishap& v);
template <class A> void io(A& a, Ball& v);
template <class A> void io(A& a, life::Beast& v);
template <class A> void io(A& a, Server::Drop& v);
template <class A> void io(A& a, Server& v);
template <class A> void io(A& a, Stage::Storm& v);
template <class A> void io(A& a, Stage::Held& v);
template <class A> void io(A& a, Crew& v);
template <class A> void io(A& a, Team::Hand_& v);
template <class A> void io(A& a, Team& v);
template <class A> void io(A& a, Stage::Cue_& v);
template <class A> void io(A& a, Stage::Reply& v);
template <class A> void io(A& a, Stage::Slips& v);
template <class A> void io(A& a, Stage::Ring::Due& v);
template <class A> void io(A& a, Stage::Ring& v);
template <class A> void io(A& a, Stage::Mist& v);
template <class A> void io(A& a, Stage::Taint& v);
template <class A> void io(A& a, Stage::Court& v);
template <class A> void io(A& a, Stage::Den& v);
template <class A> void io(A& a, Stage::Spider::Prey& v);
template <class A> void io(A& a, Stage::Spider& v);
template <class A> void io(A& a, Stage::Later& v);
template <class A> void io(A& a, Stage::Answer& v);
template <class A> void io(A& a, phys::Box& v);
template <class A> void io(A& a, Target& v);
template <class A> void io(A& a, Stage::Brush& v);
template <class A> void io(A& a, Line& v);
template <class A> void io(A& a, Convo& v);
template <class A> void io(A& a, Stage::Thread& v);
template <class A> void io(A& a, Stage::Repartee& v);
template <class A> void io(A& a, Stage::Gust& v);
template <class A> void io(A& a, Hand& v);
template <class A> void io(A& a, Stage& v);
template <class A> void io(A& a, Camera& v);
template <class A> void io(A& a, TilePool& v);
template <class A> void io(A& a, Touch& v);
template <class A> void io(A& a, Held& v);
template <class A> void io(A& a, Snip& v);
template <class A> void io(A& a, Game::Gauge& v);
template <class A> void io(A& a, Earth::Stand& v);
template <class A> void io(A& a, Game::Hero& v);
template <class A> void io(A& a, Game::Outage& v);
template <class A> void io(A& a, Game::Trail& v);
template <class A> void io(A& a, Game::Next& v);
template <class A> void io(A& a, Game::Region& v);
template <class A> void io(A& a, Game::Slide& v);
template <class A> void io(A& a, SoundGate::Past& v);
template <class A> void io(A& a, SoundGate& v);
template <class A> void io(A& a, ReelPlan::Shot& v);
template <class A> void io(A& a, ReelPlan& v);
template <class A> void io(A& a, Murmur& v);
template <class A> void io(A& a, Murmurs& v);
template <class A> void io(A& a, Game::Reel& v);
template <class A> void io(A& a, Game& v);
template <class A> void io(A& a, Heads& v) {
    F(Heads, rate) F(Heads, power) F(Heads, reach) F(Heads, deep) F(Heads, pool) F(Heads, claimed) F(Heads, next) F(Heads, heard) F(Heads, bar) F(Heads, round)
    F(Heads, spent) F(Heads, perSecond) F(Heads, unused) F(Heads, second) F(Heads, looks) F(Heads, through)
}
template <class A> void io(A& a, vec3& v) {
    F(vec3, x) F(vec3, y) F(vec3, z)
}
template <class A> void io(A& a, mind::Memory& v) {
    F(mind::Memory, what) F(mind::Memory, valence) F(mind::Memory, weight) F(mind::Memory, who) F(mind::Memory, day)
}
template <class A> void io(A& a, mind::Trace& v) {
    F(mind::Trace, at) F(mind::Trace, who) F(mind::Trace, whom) F(mind::Trace, from) F(mind::Trace, what) F(mind::Trace, valence) F(mind::Trace, weight)
    F(mind::Trace, place) F(mind::Trace, src) F(mind::Trace, end) F(mind::Trace, times) F(mind::Trace, recalls)
}
template <class A> void io(A& a, mind::Regard& v) {
    F(mind::Regard, id) F(mind::Regard, good) F(mind::Regard, bad) F(mind::Regard, first) F(mind::Regard, last) F(mind::Regard, n)
}
template <class A> void io(A& a, mind::Annals& v) {
    F(mind::Annals, log) F(mind::Annals, regard) F(mind::Annals, dread) F(mind::Annals, home) F(mind::Annals, scar) F(mind::Annals, lived)
}
template <class A> void io(A& a, mind::Trust& v) {
    F(mind::Trust, pts) F(mind::Trust, held) F(mind::Trust, proofs) F(mind::Trust, tie)
}
template <class A> void io(A& a, mind::Relation& v) {
    F(mind::Relation, id) F(mind::Relation, like) F(mind::Relation, fear) F(mind::Relation, respect) F(mind::Relation, known) F(mind::Relation, owes) F(mind::Relation, bond)
    F(mind::Relation, shared) F(mind::Relation, kin) F(mind::Relation, heat) F(mind::Relation, ire) F(mind::Relation, named) F(mind::Relation, trust) F(mind::Relation, harm)
    F(mind::Relation, hurt) F(mind::Relation, help) F(mind::Relation, helped) F(mind::Relation, tHarm) F(mind::Relation, tHurt) F(mind::Relation, tHelp)
    F(mind::Relation, tHelped) F(mind::Relation, rue) F(mind::Relation, sorry) F(mind::Relation, eased)
}
template <class A> void io(A& a, mind::Event& v) {
    F(mind::Event, type) F(mind::Event, strength) F(mind::Event, source) F(mind::Event, where) F(mind::Event, part)
}
template <class A> void io(A& a, mind::Traffic::Episode& v) {
    F(mind::Traffic::Episode, ev) F(mind::Traffic::Episode, salience) F(mind::Traffic::Episode, age) F(mind::Traffic::Episode, dwell) F(mind::Traffic::Episode, merged)
}
template <class A> void io(A& a, mind::Traffic& v) {
    F(mind::Traffic, q_) F(mind::Traffic, n_) F(mind::Traffic, focus_) F(mind::Traffic, tired_) F(mind::Traffic, load_) F(mind::Traffic, debt_) F(mind::Traffic, flowT_)
    F(mind::Traffic, reflexCool_) F(mind::Traffic, flow_) F(mind::Traffic, reflex_) F(mind::Traffic, nr_)
}
template <class A> void io(A& a, Rng& v) {
    F(Rng, s)
}
template <class A> void io(A& a, Reason::Mood& v) {
    F(Reason::Mood, pace) F(Reason::Mood, force) F(Reason::Mood, restless)
}
template <class A> void io(A& a, Reason::Cell& v) {
    F(Reason::Cell, k) F(Reason::Cell, v) F(Reason::Cell, at) F(Reason::Cell, n) F(Reason::Cell, good)
}
template <class A> void io(A& a, Reason::Tried& v) {
    F(Reason::Tried, k) F(Reason::Tried, at) F(Reason::Tried, well)
}
template <class A> void io(A& a, Reason& v) {
    F(Reason, seed_) F(Reason, now_) F(Reason, well_) F(Reason, mood_) F(Reason, cells_) F(Reason, tried_)
}
template <class A> void io(A& a, mind::Ordeal& v) {
    F(mind::Ordeal, kind) F(mind::Ordeal, part) F(mind::Ordeal, t) F(mind::Ordeal, span) F(mind::Ordeal, force)
}
template <class A> void io(A& a, mind::Context& v) {
    F(mind::Context, dt) F(mind::Context, place) F(mind::Context, dirt) F(mind::Context, dirtOnMe) F(mind::Context, dark) F(mind::Context, company) F(mind::Context, naked)
    F(mind::Context, held) F(mind::Context, lying) F(mind::Context, armless) F(mind::Context, watched) F(mind::Context, handDistance) F(mind::Context, handPos)
    F(mind::Context, handThreat) F(mind::Context, day) F(mind::Context, ageYears) F(mind::Context, lifeYears) F(mind::Context, healthyYears) F(mind::Context, months)
    F(mind::Context, blood) F(mind::Context, volume) F(mind::Context, openWounds) F(mind::Context, asleep) F(mind::Context, spot) F(mind::Context, now)
    F(mind::Context, privacy)
}
template <class A> void io(A& a, mind::Mind& v) {
    F(mind::Mind, trait) F(mind::Mind, phys) F(mind::Mind, pain) F(mind::Mind, emo) F(mind::Mind, mood) F(mind::Mind, belief) F(mind::Mind, need) F(mind::Mind, quirk)
    F(mind::Mind, assoc) F(mind::Mind, cueTrace) F(mind::Mind, habit) F(mind::Mind, memory) F(mind::Mind, memoryAt) F(mind::Mind, annals) F(mind::Mind, relations)
    F(mind::Mind, traffic) F(mind::Mind, rng) F(mind::Mind, why) F(mind::Mind, self) F(mind::Mind, quiet) F(mind::Mind, snapped) F(mind::Mind, suppressed)
    F(mind::Mind, social) F(mind::Mind, nakedDays) F(mind::Mind, misdeed) F(mind::Mind, ordeal) F(mind::Mind, torment) F(mind::Mind, sunken) F(mind::Mind, kindled)
    F(mind::Mind, swoon) F(mind::Mind, wept) F(mind::Mind, dry) F(mind::Mind, weeper) F(mind::Mind, contrary) F(mind::Mind, trust) F(mind::Mind, hand) F(mind::Mind, handWas)
    F(mind::Mind, handWhy) F(mind::Mind, handBy) F(mind::Mind, handAgo) F(mind::Mind, shamed) F(mind::Mind, grip) F(mind::Mind, white) F(mind::Mind, high)
    F(mind::Mind, bent) F(mind::Mind, clock) F(mind::Mind, stress) F(mind::Mind, hunger) F(mind::Mind, squalor) F(mind::Mind, blind) F(mind::Mind, ctx_)
    F(mind::Mind, whyT_)
}
template <class A> void io(A& a, vec4& v) {
    F(vec4, x) F(vec4, y) F(vec4, z) F(vec4, w)
}
template <class A> void io(A& a, Look& v) {
    F(Look, iris) F(Look, spacing) F(Look, eye) F(Look, mouthY) F(Look, faceY) F(Look, nose) F(Look, lips) F(Look, lids) F(Look, brow) F(Look, tint) F(Look, voice)
    F(Look, throat) F(Look, rasp)
}
template <class A> void io(A& a, Wound& v) {
    F(Wound, n) F(Wound, d) F(Wound, full) F(Wound, depth) F(Wound, jag) F(Wound, healed) F(Wound, grey) F(Wound, fresh) F(Wound, bleed) F(Wound, days)
}
template <class A> void io(A& a, Nick& v) {
    F(Nick, c) F(Nick, r) F(Nick, r0) F(Nick, raw) F(Nick, healed) F(Nick, grey) F(Nick, fresh) F(Nick, bleed)
}
template <class A> void io(A& a, Hole& v) {
    F(Hole, at) F(Hole, n) F(Hole, bleed) F(Hole, healed)
}
template <class A> void io(A& a, Limb& v) {
    F(Limb, cut) F(Limb, stump) F(Limb, healed) F(Limb, grey) F(Limb, fresh) F(Limb, bleed) F(Limb, days) F(Limb, len) F(Limb, dirt) F(Limb, blood) F(Limb, dried)
    F(Limb, sore) F(Limb, harm) F(Limb, nerve)
}
template <class A> void io(A& a, Eye& v) {
    F(Eye, gone) F(Eye, bleed) F(Eye, healed) F(Eye, hurt)
}
template <class A> void io(A& a, Band& v) {
    F(Band, y) F(Band, h) F(Band, tilt) F(Band, soak) F(Band, days) F(Band, pattern)
}
template <class A> void io(A& a, Dent& v) {
    F(Dent, c) F(Dent, n) F(Dent, r) F(Dent, depth) F(Dent, set)
}
template <class A> void io(A& a, Gash& v) {
    F(Gash, c) F(Gash, t) F(Gash, n) F(Gash, half) F(Gash, depth) F(Gash, healed) F(Gash, fresh) F(Gash, bleed)
}
template <class A> void io(A& a, Toll& v) {
    F(Toll, brain) F(Toll, daze) F(Toll, late) F(Toll, worn) F(Toll, strain) F(Toll, vigor) F(Toll, folly) F(Toll, untended) F(Toll, cause)
}
template <class A> void io(A& a, plague::Health& v) {
    F(plague::Health, load) F(plague::Health, guard) F(plague::Health, high) F(plague::Health, skin) F(plague::Health, had)
}
template <class A> void io(A& a, Sleeve& v) {
    F(Sleeve, pattern) F(Sleeve, wear) F(Sleeve, dirt) F(Sleeve, wet) F(Sleeve, torn) F(Sleeve, crumple) F(Sleeve, shift) F(Sleeve, loose) F(Sleeve, lost)
    F(Sleeve, germs) F(Sleeve, holes) F(Sleeve, hole)
}
template <class A> void io(A& a, anat::Body& v) {
    F(anat::Body, lost) F(anat::Body, oxygen) F(anat::Body, sunk) F(anat::Body, poison) F(anat::Body, spill) F(anat::Body, gone) F(anat::Body, pump) F(anat::Body, air)
    F(anat::Body, why)
}
template <class A> void io(A& a, Eraser& v) {
    F(Eraser, id) F(Eraser, seed) F(Eraser, mind) F(Eraser, shape) F(Eraser, tough) F(Eraser, pull) F(Eraser, pure) F(Eraser, mouldDef) F(Eraser, look)
    F(Eraser, wound) F(Eraser, nick) F(Eraser, hole) F(Eraser, hits) F(Eraser, arm) F(Eraser, eye) F(Eraser, band) F(Eraser, dent) F(Eraser, gash) F(Eraser, toll)
    F(Eraser, germs) F(Eraser, virus) F(Eraser, health) F(Eraser, sealed) F(Eraser, sleeve) F(Eraser, dirt) F(Eraser, wear) F(Eraser, mould) F(Eraser, rot)
    F(Eraser, grey) F(Eraser, bruise) F(Eraser, crack) F(Eraser, blood) F(Eraser, inner) F(Eraser, mouth) F(Eraser, eyes) F(Eraser, organs) F(Eraser, leak)
    F(Eraser, pool) F(Eraser, struck) F(Eraser, volume) F(Eraser, breed) F(Eraser, fatalLoss) F(Eraser, dead) F(Eraser, deadDays) F(Eraser, age) F(Eraser, life)
    F(Eraser, healthy) F(Eraser, fedDays) F(Eraser, black) F(Eraser, months) F(Eraser, ill) F(Eraser, demented) F(Eraser, joined) F(Eraser, seenShape) F(Eraser, seenTough)
    F(Eraser, seenPull) F(Eraser, lo) F(Eraser, hi) F(Eraser, cutInside_)
}
template <class A> void io(A& a, vec2& v) {
    F(vec2, x) F(vec2, y)
}
template <class A> void io(A& a, FaceGpu& v) {
    F(FaceGpu, gaze) F(FaceGpu, lid) F(FaceGpu, brow) F(FaceGpu, eye) F(FaceGpu, mouth0) F(FaceGpu, mouth1) F(FaceGpu, mouth2) F(FaceGpu, skin0) F(FaceGpu, skin1)
    F(FaceGpu, iris) F(FaceGpu, geo) F(FaceGpu, geo2) F(FaceGpu, view) F(FaceGpu, time) F(FaceGpu, tint) F(FaceGpu, seed) F(FaceGpu, mark) F(FaceGpu, gore)
}
template <class A> void io(A& a, body::HandPose& v) {
    F(body::HandPose, wrist) F(body::HandPose, fwd) F(body::HandPose, back) F(body::HandPose, curl) F(body::HandPose, spread) F(body::HandPose, elbow)
}
template <class A> void io(A& a, Mouth& v) {
    F(Mouth, level) F(Mouth, lips) F(Mouth, beat)
}
template <class A> void io(A& a, Anim& v) {
    F(Anim, face) F(Anim, hand) F(Anim, pose0) F(Anim, pose1) F(Anim, blush) F(Anim, sweat) F(Anim, mien) F(Anim, mienT) F(Anim, mienHold) F(Anim, mienScore)
    F(Anim, pairI) F(Anim, lead) F(Anim, pairT) F(Anim, act) F(Anim, actT) F(Anim, dwell) F(Anim, tempo) F(Anim, reach) F(Anim, spell) F(Anim, pause) F(Anim, gore)
    F(Anim, crouch) F(Anim, floorY) F(Anim, tall) F(Anim, tallV) F(Anim, leadNow_) F(Anim, dizzy) F(Anim, gaze) F(Anim, gazeTo) F(Anim, gazeHold) F(Anim, blink)
    F(Anim, blinkWait) F(Anim, breath) F(Anim, beat) F(Anim, t) F(Anim, sway) F(Anim, swayV) F(Anim, lastV) F(Anim, pulse) F(Anim, eyeRed) F(Anim, swell)
    F(Anim, flush) F(Anim, mouth) F(Anim, voiceLevel) F(Anim, talk) F(Anim, stress) F(Anim, lipsNow) F(Anim, voiceWait) F(Anim, say) F(Anim, about) F(Anim, sayForce)
    F(Anim, words) F(Anim, reel) F(Anim, poker) F(Anim, chew) F(Anim, lick) F(Anim, shown) F(Anim, wristP) F(Anim, wristV) F(Anim, wristOn) F(Anim, wiggle)
    F(Anim, glance) F(Anim, rng) F(Anim, swivel) F(Anim, tuck) F(Anim, tuckTo)
}
template <class A> void io(A& a, Glimpse& v) {
    F(Glimpse, who) F(Glimpse, at) F(Glimpse, eyed) F(Glimpse, asked) F(Glimpse, kept) F(Glimpse, called) F(Glimpse, sure) F(Glimpse, where) F(Glimpse, wound)
    F(Glimpse, hurt) F(Glimpse, sad) F(Glimpse, afraid) F(Glimpse, angry) F(Glimpse, scorn) F(Glimpse, glad) F(Glimpse, weak) F(Glimpse, hungry) F(Glimpse, threat)
    F(Glimpse, doing) F(Glimpse, on) F(Glimpse, bare) F(Glimpse, armed) F(Glimpse, tied) F(Glimpse, dead) F(Glimpse, still) F(Glimpse, judged)
}
template <class A> void io(A& a, Reads& v) {
    F(Reads, who) F(Reads, at) F(Reads, went) F(Reads, life) F(Reads, aim) F(Reads, sure)
}
template <class A> void io(A& a, Actor::Gasp& v) {
    F(Actor::Gasp, who) F(Actor::Gasp, good) F(Actor::Gasp, t)
}
template <class A> void io(A& a, Ways::Choice& v) {
    F(Ways::Choice, deed) F(Ways::Choice, state) F(Ways::Choice, paid) F(Ways::Choice, who) F(Ways::Choice, t)
}
template <class A> void io(A& a, Ways::Smear& v) {
    F(Ways::Smear, state) F(Ways::Smear, what) F(Ways::Smear, denied) F(Ways::Smear, by) F(Ways::Smear, t)
}
template <class A> void io(A& a, Ways::Bears& v) {
    F(Ways::Bears, of) F(Ways::Bears, by) F(Ways::Bears, t)
}
template <class A> void io(A& a, Ways::Custom& v) {
    F(Ways::Custom, with) F(Ways::Custom, word) F(Ways::Custom, hand) F(Ways::Custom, grown) F(Ways::Custom, at)
}
template <class A> void io(A& a, Ways::Regret& v) {
    F(Ways::Regret, who) F(Ways::Regret, site) F(Ways::Regret, told) F(Ways::Regret, at) F(Ways::Regret, born) F(Ways::Regret, weight)
}
template <class A> void io(A& a, Ways& v) {
    F(Ways, choice) F(Ways, grave) F(Ways, pay) F(Ways, began) F(Ways, was) F(Ways, hide) F(Ways, leak) F(Ways, hideWait) F(Ways, face) F(Ways, hands) F(Ways, seat)
    F(Ways, seatSite) F(Ways, settled) F(Ways, seatT) F(Ways, seatSay) F(Ways, ventOn) F(Ways, ventT) F(Ways, ventWait) F(Ways, test) F(Ways, testWait)
    F(Ways, testTrust) F(Ways, tests) F(Ways, smear) F(Ways, bears) F(Ways, with) F(Ways, silence) F(Ways, silenceWait) F(Ways, excuse) F(Ways, lull) F(Ways, customs)
    F(Ways, regrets) F(Ways, shunned) F(Ways, think)
}
template <class A> void io(A& a, heart::Heart& v) {
    F(heart::Heart, feel) F(heart::Heart, power) F(heart::Heart, score) F(heart::Heart, about) F(heart::Heart, held) F(heart::Heart, look) F(heart::Heart, whom)
    F(heart::Heart, worry) F(heart::Heart, prey) F(heart::Heart, glee) F(heart::Heart, tongue) F(heart::Heart, slip)
}
template <class A> void io(A& a, Actor::Voiced& v) {
    F(Actor::Voiced, what) F(Actor::Voiced, to) F(Actor::Voiced, at) F(Actor::Voiced, about)
}
template <class A> void io(A& a, life::Tiding& v) {
    F(life::Tiding, what) F(life::Tiding, spot) F(life::Tiding, hops) F(life::Tiding, heard) F(life::Tiding, beast) F(life::Tiding, about) F(life::Tiding, from)
    F(life::Tiding, origin) F(life::Tiding, belief) F(life::Tiding, weight) F(life::Tiding, at) F(life::Tiding, p) F(life::Tiding, told)
}
template <class A> void io(A& a, Order& v) {
    F(Order, act) F(Order, target) F(Order, urge) F(Order, left) F(Order, target2) F(Order, two) F(Order, lean) F(Order, ph) F(Order, style) F(Order, arm)
}
template <class A> void io(A& a, Actor::Was& v) {
    F(Actor::Was, on) F(Actor::Was, ill) F(Actor::Was, hungry) F(Actor::Was, dozes) F(Actor::Was, board) F(Actor::Was, shut) F(Actor::Was, hidden) F(Actor::Was, met)
    F(Actor::Was, stared)
}
template <class A> void io(A& a, Actor::Told& v) {
    F(Actor::Told, from) F(Actor::Told, what) F(Actor::Told, who) F(Actor::Told, at) F(Actor::Told, left) F(Actor::Told, lied)
}
template <class A> void io(A& a, will::Plan& v) {
    F(will::Plan, step) F(will::Plan, n) F(will::Plan, at) F(will::Plan, with) F(will::Plan, hope) F(will::Plan, made)
}
template <class A> void io(A& a, will::Yearning& v) {
    F(will::Yearning, what) F(will::Yearning, state) F(will::Yearning, big) F(will::Yearning, told) F(will::Yearning, who) F(will::Yearning, thing) F(will::Yearning, place)
    F(will::Yearning, power) F(will::Yearning, born) F(will::Yearning, last) F(will::Yearning, tries) F(will::Yearning, fails) F(will::Yearning, plans)
    F(will::Yearning, waits) F(will::Yearning, got) F(will::Yearning, gotAt) F(will::Yearning, shut) F(will::Yearning, shutAt) F(will::Yearning, may) F(will::Yearning, why)
    F(will::Yearning, plan)
}
template <class A> void io(A& a, will::Insight& v) {
    F(will::Insight, kind) F(will::Insight, told) F(will::Insight, who) F(will::Insight, deed) F(will::Insight, force) F(will::Insight, why) F(will::Insight, at)
}
template <class A> void io(A& a, will::Errand& v) {
    F(will::Errand, deed) F(will::Errand, tries) F(will::Errand, who) F(will::Errand, thing) F(will::Errand, born) F(will::Errand, weight)
}
template <class A> void io(A& a, will::Wants& v) {
    F(will::Wants, much) F(will::Wants, hurt) F(will::Wants, hot) F(will::Wants, fear) F(will::Wants, dead) F(will::Wants, cold) F(will::Wants, pain) F(will::Wants, strain)
    F(will::Wants, ease)
}
template <class A> void io(A& a, will::Lesson& v) {
    F(will::Lesson, deed) F(will::Lesson, place) F(will::Lesson, how) F(will::Lesson, n) F(will::Lesson, who) F(will::Lesson, win) F(will::Lesson, at)
}
template <class A> void io(A& a, will::Skill& v) {
    F(will::Skill, all)
}
template <class A> void io(A& a, will::Offer& v) {
    F(will::Offer, deed) F(will::Offer, who) F(will::Offer, thing) F(will::Offer, at) F(will::Offer, reach) F(will::Offer, far) F(will::Offer, value) F(will::Offer, odds)
    F(will::Offer, risk) F(will::Offer, like) F(will::Offer, fear) F(will::Offer, sore) F(will::Offer, strange) F(will::Offer, veto) F(will::Offer, word)
    F(will::Offer, wish) F(will::Offer, past) F(will::Offer, place) F(will::Offer, how) F(will::Offer, meant) F(will::Offer, why) F(will::Offer, gain) F(will::Offer, guess)
    F(will::Offer, sure) F(will::Offer, react)
}
template <class A> void io(A& a, will::Will& v) {
    F(will::Will, bent) F(will::Will, grown) F(will::Will, wishes) F(will::Will, insights) F(will::Will, later) F(will::Will, brought) F(will::Will, could)
    F(will::Will, brood) F(will::Will, devised) F(will::Will, changed) F(will::Will, mark) F(will::Will, made) F(will::Will, wants) F(will::Will, skill)
    F(will::Will, tired) F(will::Will, often) F(will::Will, urge) F(will::Will, nerve) F(will::Will, common) F(will::Will, now) F(will::Will, busy) F(will::Will, t)
    F(will::Will, step) F(will::Will, stuck) F(will::Will, nap) F(will::Will, met) F(will::Will, was) F(will::Will, done) F(will::Will, over) F(will::Will, overWas)
    F(will::Will, wonder) F(will::Will, overWho) F(will::Will, kind) F(will::Will, kindWho) F(will::Will, since) F(will::Will, span) F(will::Will, gap)
    F(will::Will, sour) F(will::Will, leaves) F(will::Will, poise) F(will::Will, doubt) F(will::Will, torn) F(will::Will, calm) F(will::Will, wavered) F(will::Will, chain)
    F(will::Will, chained) F(will::Will, chainT) F(will::Will, bound) F(will::Will, waits)
}
template <class A> void io(A& a, quat& v) {
    F(quat, x) F(quat, y) F(quat, z) F(quat, w)
}
template <class A> void io(A& a, Guide& v) {
    F(Guide, kind) F(Guide, ladder) F(Guide, dir) F(Guide, phase) F(Guide, t) F(Guide, y) F(Guide, stroke) F(Guide, yaw) F(Guide, at) F(Guide, along) F(Guide, q)
}
template <class A> void io(A& a, Gait& v) {
    F(Gait, kind) F(Gait, t) F(Gait, span) F(Gait, phase) F(Gait, amp) F(Gait, yaw) F(Gait, haste) F(Gait, side) F(Gait, way) F(Gait, tries) F(Gait, at)
    F(Gait, pivot) F(Gait, dir) F(Gait, lead) F(Gait, from) F(Gait, to) F(Gait, fast) F(Gait, high) F(Gait, swing) F(Gait, press) F(Gait, spring) F(Gait, springV)
    F(Gait, down) F(Gait, rest) F(Gait, daze) F(Gait, off) F(Gait, turned) F(Gait, fit) F(Gait, sink) F(Gait, roll) F(Gait, throe) F(Gait, throeWas) F(Gait, again)
    F(Gait, moved) F(Gait, limp)
}
template <class A> void io(A& a, Loss& v) {
    F(Loss, stage) F(Loss, path) F(Loss, who) F(Loss, killer) F(Loss, depth) F(Loss, t) F(Loss, checks) F(Loss, days)
}
template <class A> void io(A& a, Turf& v) {
    F(Turf, on) F(Turf, at) F(Turf, had) F(Turf, two) F(Turf, other) F(Turf, site)
}
template <class A> void io(A& a, Ken& v) {
    F(Ken, kind) F(Ken, saw) F(Ken, id) F(Ken, what) F(Ken, from) F(Ken, n) F(Ken, day) F(Ken, when) F(Ken, at) F(Ken, too) F(Ken, tooAt)
}
template <class A> void io(A& a, Pact& v) {
    F(Pact, kind) F(Pact, to) F(Pact, ml) F(Pact, about) F(Pact, what) F(Pact, left) F(Pact, asked) F(Pact, strikes) F(Pact, thing) F(Pact, at) F(Pact, reach)
}
template <class A> void io(A& a, Actor::Blow& v) {
    F(Actor::Blow, kind) F(Actor::Blow, t) F(Actor::Blow, span) F(Actor::Blow, on) F(Actor::Blow, done) F(Actor::Blow, arm)
}
template <class A> void io(A& a, Moment::Cast& v) {
    F(Moment::Cast, id) F(Moment::Cast, portrait) F(Moment::Cast, pad)
}
template <class A> void io(A& a, Moment& v) {
    F(Moment, kind) F(Moment, site) F(Moment, place) F(Moment, with) F(Moment, frames) F(Moment, other) F(Moment, at) F(Moment, weight) F(Moment, pitch)
    F(Moment, org) F(Moment, says) F(Moment, cast) F(Moment, film) F(Moment, wound) F(Moment, tells) F(Moment, bites)
}
template <class A> void io(A& a, Portrait& v) {
    F(Portrait, id) F(Portrait, film)
}
template <class A> void io(A& a, Actor::Still& v) {
    F(Actor::Still, s) F(Actor::Still, org)
}
template <class A> void io(A& a, Actor::Stir& v) {
    F(Actor::Stir, what) F(Actor::Stir, by) F(Actor::Stir, force) F(Actor::Stir, at)
}
template <class A> void io(A& a, Actor::Path& v) {
    F(Actor::Path, from) F(Actor::Path, to) F(Actor::Path, who) F(Actor::Path, far) F(Actor::Path, t)
}
template <class A> void io(A& a, Actor::Did& v) {
    F(Actor::Did, act) F(Actor::Did, at)
}
template <class A> void io(A& a, Actor::Sight& v) {
    F(Actor::Sight, id) F(Actor::Sight, at)
}
template <class A> void io(A& a, Actor::Been& v) {
    F(Actor::Been, p) F(Actor::Been, at)
}
template <class A> void io(A& a, Actor::Spoke& v) {
    F(Actor::Spoke, t) F(Actor::Spoke, at)
}
template <class A> void io(A& a, Actor::Mouthed& v) {
    F(Actor::Mouthed, key) F(Actor::Mouthed, at)
}
template <class A> void io(A& a, Tale& v) {
    F(Tale, what) F(Tale, about) F(Tale, charge) F(Tale, hops)
}
template <class A> void io(A& a, Actor::Spin& v) {
    F(Actor::Spin, deed) F(Actor::Spin, who) F(Actor::Spin, t) F(Actor::Spin, n) F(Actor::Spin, at)
}
template <class A> void io(A& a, Actor::Lost& v) {
    F(Actor::Lost, on) F(Actor::Lost, at) F(Actor::Lost, by) F(Actor::Lost, t)
}
template <class A> void io(A& a, Actor::Fetch& v) {
    F(Actor::Fetch, id) F(Actor::Fetch, whom) F(Actor::Fetch, t)
}
template <class A> void io(A& a, Actor::Rescue& v) {
    F(Actor::Rescue, id) F(Actor::Rescue, how) F(Actor::Rescue, rounds) F(Actor::Rescue, leaps) F(Actor::Rescue, t0) F(Actor::Rescue, t) F(Actor::Rescue, wait)
    F(Actor::Rescue, love) F(Actor::Rescue, back) F(Actor::Rescue, freed) F(Actor::Rescue, last)
}
template <class A> void io(A& a, Actor::Agony& v) {
    F(Actor::Agony, by) F(Actor::Agony, byHand) F(Actor::Agony, thrash) F(Actor::Agony, pleas) F(Actor::Agony, said) F(Actor::Agony, acts) F(Actor::Agony, hit)
    F(Actor::Agony, wait) F(Actor::Agony, level) F(Actor::Agony, after) F(Actor::Agony, hoarse) F(Actor::Agony, strain) F(Actor::Agony, choke) F(Actor::Agony, air)
    F(Actor::Agony, force) F(Actor::Agony, fear) F(Actor::Agony, dreadT) F(Actor::Agony, last) F(Actor::Agony, kind) F(Actor::Agony, step) F(Actor::Agony, stage)
    F(Actor::Agony, peak) F(Actor::Agony, part) F(Actor::Agony, froze)
}
template <class A> void io(A& a, Actor::Bare& v) {
    F(Actor::Bare, by) F(Actor::Bare, n) F(Actor::Bare, used) F(Actor::Bare, by2) F(Actor::Bare, of) F(Actor::Bare, deep) F(Actor::Bare, fit) F(Actor::Bare, hide)
    F(Actor::Bare, word) F(Actor::Bare, gest) F(Actor::Bare, found) F(Actor::Bare, look) F(Actor::Bare, tell) F(Actor::Bare, jeerAt) F(Actor::Bare, again)
    F(Actor::Bare, away) F(Actor::Bare, hates) F(Actor::Bare, swore)
}
template <class A> void io(A& a, Oath& v) {
    F(Oath, what) F(Oath, firm) F(Oath, left) F(Oath, quiet)
}
template <class A> void io(A& a, life::Squalor& v) {
    F(life::Squalor, of) F(life::Squalor, sum) F(life::Squalor, wait)
}
template <class A> void io(A& a, life::Dear& v) {
    F(life::Dear, cloth) F(life::Dear, toy) F(life::Dear, kind) F(life::Dear, ofCloth) F(life::Dear, ofToy) F(life::Dear, place) F(life::Dear, ofPlace)
    F(life::Dear, thief) F(life::Dear, gone) F(life::Dear, cry) F(life::Dear, since)
}
template <class A> void io(A& a, life::Keep& v) {
    F(life::Keep, how) F(life::Keep, leg) F(life::Keep, who) F(life::Keep, days) F(life::Keep, rounds) F(life::Keep, t) F(life::Keep, rage) F(life::Keep, robber)
    F(life::Keep, eaten) F(life::Keep, rite) F(life::Keep, token) F(life::Keep, cling) F(life::Keep, gone) F(life::Keep, clung)
}
template <class A> void io(A& a, life::Known& v) {
    F(life::Known, spot) F(life::Known, site) F(life::Known, poi) F(life::Known, times) F(life::Known, p) F(life::Known, joy) F(life::Known, dread) F(life::Known, at)
}
template <class A> void io(A& a, life::Atlas& v) {
    F(life::Atlas, all) F(life::Atlas, wait)
}
template <class A> void io(A& a, life::Aims& v) {
    F(life::Aims, pull) F(life::Aims, now) F(life::Aims, reached) F(life::Aims, wait)
}
template <class A> void io(A& a, life::Tour& v) {
    F(life::Tour, leg) F(life::Tour, goal) F(life::Tour, node) F(life::Tour, den) F(life::Tour, plan) F(life::Tour, party) F(life::Tour, path) F(life::Tour, step)
    F(life::Tour, seen) F(life::Tour, days) F(life::Tour, hops) F(life::Tour, at) F(life::Tour, t) F(life::Tour, stuck) F(life::Tour, wait) F(life::Tour, rest)
    F(life::Tour, tick) F(life::Tour, beast) F(life::Tour, bug) F(life::Tour, gps) F(life::Tour, told) F(life::Tour, begs) F(life::Tour, meets)
}
template <class A> void io(A& a, Severed& v) {
    F(Severed, kind) F(Severed, owner) F(Severed, seed) F(Severed, wound) F(Severed, nick) F(Severed, dent) F(Severed, gash) F(Severed, mouldDef) F(Severed, seedF)
    F(Severed, side) F(Severed, from) F(Severed, armLen) F(Severed, grey) F(Severed, dirt) F(Severed, rot) F(Severed, tint) F(Severed, lo) F(Severed, hi)
    F(Severed, volume) F(Severed, pattern) F(Severed, sleeve)
}
template <class A> void io(A& a, Bit& v) {
    F(Bit, s) F(Bit, body) F(Bit, tile) F(Bit, id) F(Bit, days) F(Bit, wet) F(Bit, held) F(Bit, keeper) F(Bit, restP) F(Bit, restQ)
}
template <class A> void io(A& a, Loose& v) {
    F(Loose, s) F(Loose, body) F(Loose, id) F(Loose, owner) F(Loose, keeper) F(Loose, seed) F(Loose, held) F(Loose, restP) F(Loose, restQ)
}
template <class A> void io(A& a, EraserGpu& v) {
    F(EraserGpu, r0) F(EraserGpu, tx) F(EraserGpu, r1) F(EraserGpu, ty) F(EraserGpu, r2) F(EraserGpu, tz) F(EraserGpu, def0) F(EraserGpu, cut) F(EraserGpu, cutI)
    F(EraserGpu, bite) F(EraserGpu, biteI) F(EraserGpu, pose0) F(EraserGpu, pose1) F(EraserGpu, press) F(EraserGpu, pressN) F(EraserGpu, skinA) F(EraserGpu, skinB)
    F(EraserGpu, tint) F(EraserGpu, faceRect) F(EraserGpu, filmRect) F(EraserGpu, seed) F(EraserGpu, faceTexel) F(EraserGpu, flags) F(EraserGpu, nBox) F(EraserGpu, sleeve)
    F(EraserGpu, sleeveB) F(EraserGpu, rim) F(EraserGpu, hole) F(EraserGpu, boxIdx) F(EraserGpu, heart) F(EraserGpu, beat) F(EraserGpu, dent) F(EraserGpu, dentN)
    F(EraserGpu, gash) F(EraserGpu, gashT) F(EraserGpu, gashN) F(EraserGpu, gashI)
}
template <class A> void io(A& a, ArmGpu& v) {
    F(ArmGpu, s) F(ArmGpu, r) F(ArmGpu, e) F(ArmGpu, cut) F(ArmGpu, w) F(ArmGpu, from) F(ArmGpu, hx) F(ArmGpu, side) F(ArmGpu, hy) F(ArmGpu, len) F(ArmGpu, hz)
    F(ArmGpu, fresh) F(ArmGpu, curl) F(ArmGpu, spread) F(ArmGpu, grip) F(ArmGpu, healed) F(ArmGpu, tint) F(ArmGpu, mark) F(ArmGpu, seed) F(ArmGpu, boxIdx)
    F(ArmGpu, nBox) F(ArmGpu, rot)
}
template <class A> void io(A& a, Actor& v) {
    F(Actor, e) F(Actor, a) F(Actor, regard_) F(Actor, reads_) F(Actor, gasp) F(Actor, ways) F(Actor, gaspT) F(Actor, lookT) F(Actor, heart) F(Actor, place)
    F(Actor, spotT) F(Actor, museT) F(Actor, spotNow) F(Actor, recounted) F(Actor, recountedAt) F(Actor, voiced) F(Actor, heardLog) F(Actor, tidings) F(Actor, body)
    F(Actor, slot) F(Actor, tile) F(Actor, held) F(Actor, lying) F(Actor, air) F(Actor, airT) F(Actor, groundT) F(Actor, order) F(Actor, think) F(Actor, foe)
    F(Actor, busy) F(Actor, tearT) F(Actor, peckT) F(Actor, splashed) F(Actor, flow) F(Actor, hop) F(Actor, squash) F(Actor, tall) F(Actor, tug) F(Actor, stretch)
    F(Actor, neckY) F(Actor, neck) F(Actor, thrown) F(Actor, handKind) F(Actor, visits) F(Actor, passed) F(Actor, escapee) F(Actor, homeOwned) F(Actor, hidden)
    F(Actor, speaking) F(Actor, jolt) F(Actor, under) F(Actor, was_) F(Actor, clip) F(Actor, pitch) F(Actor, lasting) F(Actor, loudness) F(Actor, words)
    F(Actor, take) F(Actor, made) F(Actor, said) F(Actor, sound) F(Actor, talking) F(Actor, talked) F(Actor, lastTalk) F(Actor, jaws) F(Actor, venom) F(Actor, bellyT)
    F(Actor, pleaT) F(Actor, standT) F(Actor, perilT) F(Actor, tugT) F(Actor, fled) F(Actor, shouted) F(Actor, was) F(Actor, refusedBy) F(Actor, refusedT)
    F(Actor, excused) F(Actor, gossip) F(Actor, gossipAt) F(Actor, settled) F(Actor, told) F(Actor, wear) F(Actor, wearT) F(Actor, will) F(Actor, guide)
    F(Actor, gait) F(Actor, sole) F(Actor, go) F(Actor, goT) F(Actor, struckBy) F(Actor, struckT) F(Actor, retch) F(Actor, retchT) F(Actor, reunion) F(Actor, loss)
    F(Actor, mate) F(Actor, vow) F(Actor, turf) F(Actor, tieT) F(Actor, kenT) F(Actor, ken) F(Actor, pacts) F(Actor, blow) F(Actor, putty) F(Actor, rag)
    F(Actor, ragOf) F(Actor, lore) F(Actor, leads) F(Actor, ammo) F(Actor, loaded) F(Actor, wants) F(Actor, gifts) F(Actor, gifted) F(Actor, past) F(Actor, album)
    F(Actor, last_) F(Actor, strip_) F(Actor, stirs_) F(Actor, stirAt_) F(Actor, lantern) F(Actor, since) F(Actor, memT) F(Actor, shoot) F(Actor, dying)
    F(Actor, fading) F(Actor, farewell) F(Actor, lastFoe) F(Actor, foeT) F(Actor, vainT) F(Actor, marks) F(Actor, span) F(Actor, wayT) F(Actor, wayTo) F(Actor, wayAt)
    F(Actor, paths) F(Actor, did) F(Actor, sights) F(Actor, been) F(Actor, spoke) F(Actor, mouthed) F(Actor, fought) F(Actor, argued) F(Actor, beat) F(Actor, beatOf)
    F(Actor, shifted) F(Actor, idle) F(Actor, rank) F(Actor, cutT) F(Actor, cried) F(Actor, ached) F(Actor, breath) F(Actor, mute) F(Actor, addr) F(Actor, wishes)
    F(Actor, hopeT) F(Actor, sayT) F(Actor, unheard) F(Actor, stole) F(Actor, toldHim) F(Actor, turnT) F(Actor, freed) F(Actor, spooked) F(Actor, step)
    F(Actor, wise) F(Actor, braced) F(Actor, sly) F(Actor, faked) F(Actor, tellT) F(Actor, heard) F(Actor, pinned) F(Actor, nail) F(Actor, nailed) F(Actor, pinT)
    F(Actor, gloat) F(Actor, guilt) F(Actor, corpseT) F(Actor, wriggle) F(Actor, lodged) F(Actor, lodgedAt) F(Actor, tale) F(Actor, item) F(Actor, lastHaul)
    F(Actor, load) F(Actor, strawT) F(Actor, belly) F(Actor, bladder) F(Actor, gas) F(Actor, gasMax) F(Actor, windT) F(Actor, windP) F(Actor, windAt) F(Actor, windK)
    F(Actor, clench) F(Actor, unclench) F(Actor, blush) F(Actor, airs) F(Actor, brim) F(Actor, fright) F(Actor, dousedT) F(Actor, leak) F(Actor, urge) F(Actor, runs)
    F(Actor, illWas) F(Actor, sickSay) F(Actor, shunT) F(Actor, outcast) F(Actor, cheatT) F(Actor, oddT) F(Actor, webT) F(Actor, bodyT) F(Actor, makeT)
    F(Actor, tattle) F(Actor, spare_) F(Actor, cheat) F(Actor, payback) F(Actor, paybackT) F(Actor, carriesFly) F(Actor, wowed) F(Actor, fused) F(Actor, fuseLead)
    F(Actor, fuseT) F(Actor, strain) F(Actor, nearT) F(Actor, missT) F(Actor, climbs) F(Actor, loud) F(Actor, pocketAsk) F(Actor, lodger) F(Actor, stray)
    F(Actor, paired) F(Actor, spin) F(Actor, yearnT) F(Actor, paneT) F(Actor, outT) F(Actor, signT) F(Actor, begT) F(Actor, fuseAt) F(Actor, fuseQ) F(Actor, crewKind_)
    F(Actor, crewRank) F(Actor, merit) F(Actor, drill) F(Actor, warnWho) F(Actor, warnStep) F(Actor, greeted) F(Actor, warnT) F(Actor, turfT) F(Actor, dressT)
    F(Actor, lost) F(Actor, fetch) F(Actor, saves) F(Actor, notedT) F(Actor, awareT) F(Actor, caredT) F(Actor, wellT) F(Actor, sated) F(Actor, satedAt)
    F(Actor, toolSeen) F(Actor, met) F(Actor, agony) F(Actor, bare) F(Actor, oath) F(Actor, squalor) F(Actor, gropeT) F(Actor, trip) F(Actor, bites) F(Actor, dear)
    F(Actor, keep) F(Actor, atlas) F(Actor, aims) F(Actor, tour) F(Actor, penT) F(Actor, freeT) F(Actor, doneSeen) F(Actor, sold) F(Actor, war) F(Actor, warRole)
    F(Actor, ledBy) F(Actor, warN) F(Actor, warT) F(Actor, wedgeP) F(Actor, wedgeT) F(Actor, wedged) F(Actor, hushed) F(Actor, said_) F(Actor, agreed) F(Actor, agreedT)
    F(Actor, seekT) F(Actor, begT_) F(Actor, begW_) F(Actor, seeks) F(Actor, turnedDown) F(Actor, nosed) F(Actor, rite) F(Actor, burn) F(Actor, burnT) F(Actor, burnWay)
    F(Actor, grabT) F(Actor, wants_) F(Actor, spill) F(Actor, kinT) F(Actor, bind) F(Actor, gang) F(Actor, ward) F(Actor, wardT) F(Actor, purse) F(Actor, relic)
    F(Actor, packBits) F(Actor, packLoose) F(Actor, bolted) F(Actor, regard) F(Actor, regardT) F(Actor, waitT) F(Actor, waitUp) F(Actor, restP) F(Actor, restQ)
    F(Actor, g) F(Actor, arms) F(Actor, upAxis)
}
template <class A> void io(A& a, Parcel& v) {
    F(Parcel, in) F(Parcel, s) F(Parcel, wait) F(Parcel, whole) F(Parcel, bulge) F(Parcel, bulgeTo) F(Parcel, shake) F(Parcel, knock) F(Parcel, at) F(Parcel, wild)
    F(Parcel, counted) F(Parcel, bad) F(Parcel, paid) F(Parcel, seed)
}
template <class A> void io(A& a, Tally& v) {
    F(Tally, boxes) F(Tally, bad) F(Tally, recycled) F(Tally, returned) F(Tally, pay) F(Tally, extra) F(Tally, fineBox) F(Tally, fineCruelty) F(Tally, fineTheft)
    F(Tally, fineFilth) F(Tally, raise) F(Tally, rent) F(Tally, audit) F(Tally, worth) F(Tally, promoted)
}
template <class A> void io(A& a, Carton& v) {
    F(Carton, lid) F(Carton, tape) F(Carton, label) F(Carton, arrive) F(Carton, shut) F(Carton, sealed)
}
template <class A> void io(A& a, Career& v) {
    F(Career, merit) F(Career, pace) F(Career, boom) F(Career, boomTo) F(Career, boomDays) F(Career, rank) F(Career, deputy) F(Career, rents) F(Career, chair)
    F(Career, wish) F(Career, off) F(Career, extra) F(Career, month) F(Career, boxes) F(Career, shipped) F(Career, pitted) F(Career, recycled) F(Career, died)
    F(Career, days)
}
template <class A> void io(A& a, Abroad& v) {
    F(Abroad, a) F(Abroad, left) F(Abroad, back) F(Abroad, joy) F(Abroad, best)
}
template <class A> void io(A& a, Listing& v) {
    F(Listing, seed) F(Listing, pattern) F(Listing, price) F(Listing, own) F(Listing, quality) F(Listing, age) F(Listing, gone) F(Listing, sale)
}
template <class A> void io(A& a, Note& v) {
    F(Note, id) F(Note, pattern) F(Note, goal) F(Note, hour) F(Note, minute) F(Note, back)
}
template <class A> void io(A& a, Viewpoint& v) {
    F(Viewpoint, p) F(Viewpoint, yaw) F(Viewpoint, pitch)
}
template <class A> void io(A& a, Fly& v) {
    F(Fly, state) F(Fly, p) F(Fly, v) F(Fly, q) F(Fly, goal) F(Fly, prey) F(Fly, perch) F(Fly, t) F(Fly, hp) F(Fly, wing) F(Fly, size) F(Fly, held) F(Fly, sips)
    F(Fly, detour) F(Fly, full) F(Fly, ill) F(Fly, germ)
}
template <class A> void io(A& a, Crumbs& v) {
    F(Crumbs, p) F(Crumbs, ml) F(Crumbs, black) F(Crumbs, food) F(Crumbs, owner) F(Crumbs, rubbed) F(Crumbs, v)
}
template <class A> void io(A& a, Thing& v) {
    F(Thing, kind) F(Thing, id) F(Thing, body) F(Thing, holder) F(Thing, side) F(Thing, owner) F(Thing, rounds) F(Thing, held) F(Thing, seed) F(Thing, blood)
    F(Thing, away) F(Thing, restP) F(Thing, restQ)
}
template <class A> void io(A& a, Cage& v) {
    F(Cage, level) F(Cage, door) F(Cage, window) F(Cage, cloth) F(Cage, latched) F(Cage, seat) F(Cage, doorA) F(Cage, windowA) F(Cage, clothA) F(Cage, owner)
    F(Cage, hoarder)
}
template <class A> void io(A& a, Feeder& v) {
    F(Feeder, there) F(Feeder, at) F(Feeder, mix) F(Feeder, wait)
}
template <class A> void io(A& a, Ladder& v) {
    F(Ladder, x) F(Ladder, from)
}
template <class A> void io(A& a, TankPlan& v) {
    F(TankPlan, w) F(TankPlan, d) F(TankPlan, floors) F(TankPlan, ladders) F(TankPlan, rooms) F(TankPlan, x0)
}
template <class A> void io(A& a, phys::Body& v) {
    F(phys::Body, on) F(phys::Body, p) F(phys::Body, q) F(phys::Body, v) F(phys::Body, w) F(phys::Body, h) F(phys::Body, invM) F(phys::Body, invI) F(phys::Body, friction)
    F(phys::Body, restitution) F(phys::Body, slick) F(phys::Body, ground) F(phys::Body, linDamp) F(phys::Body, angDamp) F(phys::Body, gravity) F(phys::Body, mat)
    F(phys::Body, mask) F(phys::Body, layer) F(phys::Body, user) F(phys::Body, idle) F(phys::Body, asleep) F(phys::Body, ball) F(phys::Body, hollow) F(phys::Body, rail)
    F(phys::Body, railK) F(phys::Body, railC) F(phys::Body, railMax) F(phys::Body, held) F(phys::Body, through) F(phys::Body, lifted) F(phys::Body, grip)
    F(phys::Body, target) F(phys::Body, targetQ) F(phys::Body, holdForce) F(phys::Body, holdTorque) F(phys::Body, holdRate) F(phys::Body, holdRateQ) F(phys::Body, p0)
    F(phys::Body, q0)
}
template <class A> void io(A& a, mat3& v) {
    F(mat3, c)
}
template <class A> void io(A& a, phys::Static& v) {
    F(phys::Static, c) F(phys::Static, r) F(phys::Static, h) F(phys::Static, mat) F(phys::Static, id) F(phys::Static, friction) F(phys::Static, restitution)
    F(phys::Static, disc) F(phys::Static, on) F(phys::Static, open) F(phys::Static, ground) F(phys::Static, anchor) F(phys::Static, surfaceVel) F(phys::Static, spin)
    F(phys::Static, rides) F(phys::Static, c0) F(phys::Static, out) F(phys::Static, c1) F(phys::Static, r0) F(phys::Static, jut)
}
template <class A> void io(A& a, phys::Hit& v) {
    F(phys::Hit, a) F(phys::Hit, b) F(phys::Hit, part) F(phys::Hit, p) F(phys::Hit, n) F(phys::Hit, speed) F(phys::Hit, impulse)
}
template <class A> void io(A& a, phys::World::Touch& v) {
    F(phys::World::Touch, a) F(phys::World::Touch, b) F(phys::World::Touch, n)
}
template <class A> void io(A& a, phys::World::Contact& v) {
    F(phys::World::Contact, p) F(phys::World::Contact, ra) F(phys::World::Contact, rb) F(phys::World::Contact, depth) F(phys::World::Contact, pn) F(phys::World::Contact, pt1)
    F(phys::World::Contact, pt2) F(phys::World::Contact, mn) F(phys::World::Contact, mt1) F(phys::World::Contact, mt2) F(phys::World::Contact, bias) F(phys::World::Contact, vn0)
    F(phys::World::Contact, top)
}
template <class A> void io(A& a, phys::World::Manifold& v) {
    F(phys::World::Manifold, a) F(phys::World::Manifold, b) F(phys::World::Manifold, part) F(phys::World::Manifold, n) F(phys::World::Manifold, t1) F(phys::World::Manifold, t2)
    F(phys::World::Manifold, count) F(phys::World::Manifold, c) F(phys::World::Manifold, fric) F(phys::World::Manifold, rest) F(phys::World::Manifold, of)
    F(phys::World::Manifold, surf)
}
template <class A> void io(A& a, phys::World& v) {
    F(phys::World, bodies) F(phys::World, statics) F(phys::World, hits) F(phys::World, gravity) F(phys::World, airless) F(phys::World, touches) F(phys::World, had_)
    F(phys::World, may_) F(phys::World, in_) F(phys::World, man_) F(phys::World, old_) F(phys::World, support_) F(phys::World, acc_)
}
template <class A> void io(A& a, Drop& v) {
    F(Drop, p) F(Drop, v) F(Drop, r) F(Drop, age) F(Drop, kind) F(Drop, link) F(Drop, owner) F(Drop, seed) F(Drop, stream) F(Drop, neck)
}
template <class A> void io(A& a, Puff& v) {
    F(Puff, kind) F(Puff, p) F(Puff, v) F(Puff, r) F(Puff, t) F(Puff, life) F(Puff, dens) F(Puff, seed) F(Puff, room) F(Puff, share)
}
template <class A> void io(A& a, Patch& v) {
    F(Patch, o) F(Patch, u) F(Patch, v) F(Patch, n) F(Patch, w) F(Patch, h) F(Patch, anchor) F(Patch, wet) F(Patch, dried) F(Patch, grime)
}
template <class A> void io(A& a, Splat& v) {
    F(Splat, tile) F(Splat, uv) F(Splat, size) F(Splat, rot) F(Splat, kind) F(Splat, amount) F(Splat, seed)
}
template <class A> void io(A& a, Lay& v) {
    F(Lay, p) F(Lay, n) F(Lay, along) F(Lay, r) F(Lay, asp) F(Lay, kind) F(Lay, amount) F(Lay, seed) F(Lay, anchor) F(Lay, dom)
}
template <class A> void io(A& a, Fluids::Landing& v) {
    F(Fluids::Landing, patch) F(Fluids::Landing, target) F(Fluids::Landing, p) F(Fluids::Landing, r) F(Fluids::Landing, kind) F(Fluids::Landing, owner)
}
template <class A> void io(A& a, Fluids::Spot& v) {
    F(Fluids::Spot, p) F(Fluids::Spot, n) F(Fluids::Spot, wet) F(Fluids::Spot, dried) F(Fluids::Spot, grime)
}
template <class A> void io(A& a, Fluids::Rill& v) {
    F(Fluids::Rill, on) F(Fluids::Rill, which) F(Fluids::Rill, uv) F(Fluids::Rill, p) F(Fluids::Rill, n) F(Fluids::Rill, rest) F(Fluids::Rill, rn) F(Fluids::Rill, V)
    F(Fluids::Rill, water) F(Fluids::Rill, U) F(Fluids::Rill, age) F(Fluids::Rill, still) F(Fluids::Rill, way) F(Fluids::Rill, turned) F(Fluids::Rill, trail)
    F(Fluids::Rill, owed) F(Fluids::Rill, seed) F(Fluids::Rill, rim) F(Fluids::Rill, amber) F(Fluids::Rill, last) F(Fluids::Rill, lastR)
}
template <class A> void io(A& a, Fluids::Streak& v) {
    F(Fluids::Streak, body) F(Fluids::Streak, a) F(Fluids::Streak, b) F(Fluids::Streak, n) F(Fluids::Streak, r) F(Fluids::Streak, t) F(Fluids::Streak, water)
    F(Fluids::Streak, seed)
}
template <class A> void io(A& a, Fluids::Pool& v) {
    F(Fluids::Pool, patch) F(Fluids::Pool, uv) F(Fluids::Pool, cc) F(Fluids::Pool, t) F(Fluids::Pool, solid) F(Fluids::Pool, p)
}
template <class A> void io(A& a, Fluids::Trace& v) {
    F(Fluids::Trace, stream) F(Fluids::Trace, patch) F(Fluids::Trace, uv) F(Fluids::Trace, t)
}
template <class A> void io(A& a, Fluids& v) {
    F(Fluids, drops) F(Fluids, puffs) F(Fluids, patches) F(Fluids, splats) F(Fluids, lays) F(Fluids, origin) F(Fluids, stand) F(Fluids, pull) F(Fluids, landed)
    F(Fluids, rng) F(Fluids, drawn_) F(Fluids, spots) F(Fluids, scoured_) F(Fluids, rills) F(Fluids, streaks) F(Fluids, ring) F(Fluids, laid_) F(Fluids, shed_)
    F(Fluids, pools_) F(Fluids, traces_)
}
template <class A> void io(A& a, Misdeed& v) {
    F(Misdeed, kind) F(Misdeed, weight) F(Misdeed, at)
}
template <class A> void io(A& a, Happening& v) {
    F(Happening, kind) F(Happening, who) F(Happening, at) F(Happening, t)
}
template <class A> void io(A& a, Stage::Whiff& v) {
    F(Stage::Whiff, p) F(Stage::Whiff, s) F(Stage::Whiff, t) F(Stage::Whiff, from) F(Stage::Whiff, id) F(Stage::Whiff, loud)
}
template <class A> void io(A& a, life::Wet& v) {
    F(life::Wet, p) F(life::Wet, ml) F(life::Wet, trace) F(life::Wet, from)
}
template <class A> void io(A& a, Stage::Dreams& v) {
    F(Stage::Dreams, born) F(Stage::Dreams, big) F(Stage::Dreams, clash) F(Stage::Dreams, plans) F(Stage::Dreams, steps) F(Stage::Dreams, blank) F(Stage::Dreams, taken)
    F(Stage::Dreams, changed) F(Stage::Dreams, given) F(Stage::Dreams, turned) F(Stage::Dreams, faded) F(Stage::Dreams, done) F(Stage::Dreams, nights) F(Stage::Dreams, said)
    F(Stage::Dreams, of) F(Stage::Dreams, kinds)
}
template <class A> void io(A& a, life::Board::Voice& v) {
    F(life::Board::Voice, id) F(life::Board::Voice, want) F(life::Board::Voice, said) F(life::Board::Voice, heard) F(life::Board::Voice, off)
}
template <class A> void io(A& a, life::Board::Task& v) {
    F(life::Board::Task, plan) F(life::Board::Task, poi) F(life::Board::Task, yes) F(life::Board::Task, at) F(life::Board::Task, meet)
}
template <class A> void io(A& a, life::Board& v) {
    F(life::Board, voices) F(life::Board, todo) F(life::Board, now) F(life::Board, turn) F(life::Board, rounds) F(life::Board, t) F(life::Board, wait) F(life::Board, open)
}
template <class A> void io(A& a, Council& v) {
    F(Council, step) F(Council, ring) F(Council, turn) F(Council, lead) F(Council, speaker) F(Council, top) F(Council, at) F(Council, t) F(Council, wait)
    F(Council, said) F(Council, settled) F(Council, board)
}
template <class A> void io(A& a, Parley& v) {
    F(Parley, step) F(Parley, commune) F(Parley, a) F(Parley, b) F(Parley, t) F(Parley, wait)
}
template <class A> void io(A& a, life::Commune::Mate& v) {
    F(life::Commune::Mate, id) F(life::Commune::Mate, missed) F(life::Commune::Mate, told) F(life::Commune::Mate, here) F(life::Commune::Mate, office) F(life::Commune::Mate, refused)
}
template <class A> void io(A& a, life::Minutes& v) {
    F(life::Minutes, day) F(life::Minutes, lead) F(life::Minutes, hour) F(life::Minutes, place) F(life::Minutes, people) F(life::Minutes, plan) F(life::Minutes, joined)
    F(life::Minutes, left) F(life::Minutes, dead) F(life::Minutes, told) F(life::Minutes, by)
}
template <class A> void io(A& a, life::War::Man& v) {
    F(life::War::Man, id) F(life::War::Man, role) F(life::War::Man, forced) F(life::War::Man, in)
}
template <class A> void io(A& a, life::War& v) {
    F(life::War, aim) F(life::War, step) F(life::War, men) F(life::War, freed) F(life::War, lead) F(life::War, hits) F(life::War, t) F(life::War, next)
    F(life::War, stopped) F(life::War, fought) F(life::War, won) F(life::War, lost) F(life::War, saved) F(life::War, stops) F(life::War, last) F(life::War, lastWon)
}
template <class A> void io(A& a, life::Commune& v) {
    F(life::Commune, scale) F(life::Commune, id) F(life::Commune, lead) F(life::Commune, second) F(life::Commune, born) F(life::Commune, place) F(life::Commune, hour)
    F(life::Commune, spirit) F(life::Commune, all) F(life::Commune, barred) F(life::Commune, stage) F(life::Commune, t) F(life::Commune, met) F(life::Commune, grudge)
    F(life::Commune, joined) F(life::Commune, left) F(life::Commune, dead) F(life::Commune, book) F(life::Commune, people) F(life::Commune, wary) F(life::Commune, rule)
    F(life::Commune, unrest) F(life::Commune, store) F(life::Commune, coups) F(life::Commune, war)
}
template <class A> void io(A& a, Car& v) {
    F(Car, round) F(Car, s) F(Car, v) F(Car, wait) F(Car, kind) F(Car, paint) F(Car, p) F(Car, h) F(Car, roll) F(Car, held) F(Car, noise) F(Car, away) F(Car, in)
    F(Car, steer) F(Car, nod) F(Car, blind) F(Car, hurt)
}
template <class A> void io(A& a, stride::Foot& v) {
    F(stride::Foot, at) F(stride::Foot, from) F(stride::Foot, yaw) F(stride::Foot, yaw0) F(stride::Foot, air)
}
template <class A> void io(A& a, stride::Walk& v) {
    F(stride::Walk, p) F(stride::Walk, yaw) F(stride::Walk, v) F(stride::Walk, turn) F(stride::Walk, ph) F(stride::Walk, foot) F(stride::Walk, hip) F(stride::Walk, look)
    F(stride::Walk, seen) F(stride::Walk, sway) F(stride::Walk, breath) F(stride::Walk, busy) F(stride::Walk, landed)
}
template <class A> void io(A& a, Folk& v) {
    F(Folk, model) F(Folk, tall) F(Folk, pace) F(Folk, w) F(Folk, from) F(Folk, to) F(Folk, along) F(Folk, aside) F(Folk, wait) F(Folk, still) F(Folk, look)
    F(Folk, noise) F(Folk, mood) F(Folk, seen) F(Folk, id) F(Folk, turn) F(Folk, job) F(Folk, step) F(Folk, t) F(Folk, tempo) F(Folk, goal) F(Folk, with)
}
template <class A> void io(A& a, Mishap& v) {
    F(Mishap, kind) F(Mishap, step) F(Mishap, a) F(Mishap, b) F(Mishap, t) F(Mishap, wait) F(Mishap, at)
}
template <class A> void io(A& a, Ball& v) {
    F(Ball, p) F(Ball, v) F(Ball, q) F(Ball, to) F(Ball, rest)
}
template <class A> void io(A& a, life::Beast& v) {
    F(life::Beast, state) F(life::Beast, kind) F(life::Beast, id) F(life::Beast, prey) F(life::Beast, family) F(life::Beast, node) F(life::Beast, next)
    F(life::Beast, home) F(life::Beast, p) F(life::Beast, to) F(life::Beast, parent) F(life::Beast, life) F(life::Beast, lost) F(life::Beast, bite) F(life::Beast, hold)
    F(life::Beast, yaw) F(life::Beast, t) F(life::Beast, fed) F(life::Beast, age) F(life::Beast, size) F(life::Beast, gait) F(life::Beast, high) F(life::Beast, wait)
    F(life::Beast, scare)
}
template <class A> void io(A& a, Server::Drop& v) {
    F(Server::Drop, p) F(Server::Drop, v) F(Server::Drop, t) F(Server::Drop, from)
}
template <class A> void io(A& a, Server& v) {
    F(Server, there) F(Server, at) F(Server, push) F(Server, bossT) F(Server, said) F(Server, boss) F(Server, line) F(Server, falling) F(Server, hits) F(Server, shared)
    F(Server, kept) F(Server, waited) F(Server, fights) F(Server, paid)
}
template <class A> void io(A& a, Stage::Storm& v) {
    F(Stage::Storm, on) F(Stage::Storm, back) F(Stage::Storm, done) F(Stage::Storm, aim) F(Stage::Storm, commune) F(Stage::Storm, lead) F(Stage::Storm, hits)
    F(Stage::Storm, freed) F(Stage::Storm, men) F(Stage::Storm, lost) F(Stage::Storm, t) F(Stage::Storm, call) F(Stage::Storm, jam) F(Stage::Storm, wait)
    F(Stage::Storm, way) F(Stage::Storm, mark) F(Stage::Storm, out)
}
template <class A> void io(A& a, Stage::Held& v) {
    F(Stage::Held, id) F(Stage::Held, site) F(Stage::Held, state)
}
template <class A> void io(A& a, Crew& v) {
    F(Crew, lead) F(Crew, kind) F(Crew, born) F(Crew, unity) F(Crew, home) F(Crew, settled) F(Crew, doing) F(Crew, beat) F(Crew, subject) F(Crew, t) F(Crew, wait)
    F(Crew, centre) F(Crew, cast) F(Crew, lately)
}
template <class A> void io(A& a, Team::Hand_& v) {
    F(Team::Hand_, id) F(Team::Hand_, task) F(Team::Hand_, state) F(Team::Hand_, t)
}
template <class A> void io(A& a, Team& v) {
    F(Team, boss) F(Team, victim) F(Team, t) F(Team, wait) F(Team, calm) F(Team, need) F(Team, hands) F(Team, over)
}
template <class A> void io(A& a, Stage::Cue_& v) {
    F(Stage::Cue_, wait) F(Stage::Cue_, id) F(Stage::Cue_, crew) F(Stage::Cue_, doing) F(Stage::Cue_, beat) F(Stage::Cue_, index) F(Stage::Cue_, late)
}
template <class A> void io(A& a, Stage::Reply& v) {
    F(Stage::Reply, wait) F(Stage::Reply, id) F(Stage::Reply, host) F(Stage::Reply, what)
}
template <class A> void io(A& a, Stage::Slips& v) {
    F(Stage::Slips, face) F(Stage::Slips, hand) F(Stage::Slips, words) F(Stage::Slips, deed) F(Stage::Slips, ledger) F(Stage::Slips, mixed) F(Stage::Slips, apart)
}
template <class A> void io(A& a, Stage::Ring::Due& v) {
    F(Stage::Ring::Due, wait) F(Stage::Ring::Due, id) F(Stage::Ring::Due, beat) F(Stage::Ring::Due, index)
}
template <class A> void io(A& a, Stage::Ring& v) {
    F(Stage::Ring, kind) F(Stage::Ring, beat) F(Stage::Ring, round) F(Stage::Ring, lead) F(Stage::Ring, lastLead) F(Stage::Ring, news) F(Stage::Ring, count)
    F(Stage::Ring, t) F(Stage::Ring, wait) F(Stage::Ring, lid) F(Stage::Ring, ids) F(Stage::Ring, due) F(Stage::Ring, lately)
}
template <class A> void io(A& a, Stage::Mist& v) {
    F(Stage::Mist, p) F(Stage::Mist, v) F(Stage::Mist, s) F(Stage::Mist, t) F(Stage::Mist, germ) F(Stage::Mist, from)
}
template <class A> void io(A& a, Stage::Taint& v) {
    F(Stage::Taint, p) F(Stage::Taint, s) F(Stage::Taint, germ)
}
template <class A> void io(A& a, Stage::Court& v) {
    F(Stage::Court, step) F(Stage::Court, accused) F(Stage::Court, accuser) F(Stage::Court, judge) F(Stage::Court, crime) F(Stage::Court, speaker) F(Stage::Court, yes)
    F(Stage::Court, no) F(Stage::Court, truly) F(Stage::Court, admits) F(Stage::Court, guilty) F(Stage::Court, at) F(Stage::Court, t) F(Stage::Court, wait)
    F(Stage::Court, ring)
}
template <class A> void io(A& a, Stage::Den& v) {
    F(Stage::Den, state) F(Stage::Den, at) F(Stage::Den, deep) F(Stage::Den, days) F(Stage::Den, masked) F(Stage::Den, shown)
}
template <class A> void io(A& a, Stage::Spider::Prey& v) {
    F(Stage::Spider::Prey, p) F(Stage::Spider::Prey, size) F(Stage::Spider::Prey, left)
}
template <class A> void io(A& a, Stage::Spider& v) {
    F(Stage::Spider, there) F(Stage::Spider, p) F(Stage::Spider, to) F(Stage::Spider, web) F(Stage::Spider, full) F(Stage::Spider, t) F(Stage::Spider, scare)
    F(Stage::Spider, call) F(Stage::Spider, wait) F(Stage::Spider, walk) F(Stage::Spider, friends) F(Stage::Spider, caught)
}
template <class A> void io(A& a, Stage::Later& v) {
    F(Stage::Later, t) F(Stage::Later, to) F(Stage::Later, ev)
}
template <class A> void io(A& a, Stage::Answer& v) {
    F(Stage::Answer, t) F(Stage::Answer, who) F(Stage::Answer, to) F(Stage::Answer, topic) F(Stage::Answer, force) F(Stage::Answer, late) F(Stage::Answer, odd)
}
template <class A> void io(A& a, phys::Box& v) {
    F(phys::Box, c) F(phys::Box, r) F(phys::Box, h)
}
template <class A> void io(A& a, Target& v) {
    F(Target, id) F(Target, tile) F(Target, box) F(Target, lo)
}
template <class A> void io(A& a, Stage::Brush& v) {
    F(Stage::Brush, a) F(Stage::Brush, b) F(Stage::Brush, at) F(Stage::Brush, speed)
}
template <class A> void io(A& a, Line& v) {
    F(Line, move) F(Line, arg) F(Line, about) F(Line, topic) F(Line, link) F(Line, subj) F(Line, spot) F(Line, so) F(Line, whom)
}
template <class A> void io(A& a, Convo& v) {
    F(Convo, who) F(Convo, turn) F(Convo, line) F(Convo, n) F(Convo, at) F(Convo, open) F(Convo, wait) F(Convo, t) F(Convo, turns) F(Convo, budget) F(Convo, done)
    F(Convo, aim) F(Convo, last) F(Convo, plan) F(Convo, person) F(Convo, thing) F(Convo, price) F(Convo, crime) F(Convo, news) F(Convo, seek) F(Convo, spot)
    F(Convo, named) F(Convo, view) F(Convo, lied) F(Convo, told) F(Convo, going) F(Convo, urged) F(Convo, agreed) F(Convo, struck) F(Convo, sour) F(Convo, rob)
    F(Convo, blamed) F(Convo, telling) F(Convo, noted) F(Convo, lull) F(Convo, chimed) F(Convo, teller) F(Convo, facts) F(Convo, asked) F(Convo, carry)
    F(Convo, bye) F(Convo, over) F(Convo, leaves) F(Convo, from) F(Convo, called) F(Convo, stalled) F(Convo, themeWho) F(Convo, themeSpot) F(Convo, known)
    F(Convo, themeTone) F(Convo, matter) F(Convo, spoken) F(Convo, since) F(Convo, query) F(Convo, asker) F(Convo, due) F(Convo, thanked) F(Convo, reply)
    F(Convo, answering) F(Convo, ready) F(Convo, quizzed) F(Convo, tiding)
}
template <class A> void io(A& a, Stage::Thread& v) {
    F(Stage::Thread, at) F(Stage::Thread, c)
}
template <class A> void io(A& a, Stage::Repartee& v) {
    F(Stage::Repartee, t) F(Stage::Repartee, who) F(Stage::Repartee, to) F(Stage::Repartee, l) F(Stage::Repartee, tries) F(Stage::Repartee, alone)
}
template <class A> void io(A& a, Stage::Gust& v) {
    F(Stage::Gust, p) F(Stage::Gust, n) F(Stage::Gust, r) F(Stage::Gust, v) F(Stage::Gust, of)
}
template <class A> void io(A& a, Hand& v) {
    F(Hand, there) F(Hand, p) F(Hand, v) F(Hand, holding) F(Hand, tool)
}
template <class A> void io(A& a, Stage& v) {
    F(Stage, unseen_) F(Stage, site) F(Stage, actors) F(Stage, bits) F(Stage, loose) F(Stage, flies) F(Stage, crumbs) F(Stage, things) F(Stage, cages) F(Stage, feeders)
    F(Stage, second) F(Stage, podThere) F(Stage, podOpen) F(Stage, podDoorA) F(Stage, podLid) F(Stage, podLidA) F(Stage, podP) F(Stage, podA) F(Stage, podQ)
    F(Stage, podBody) F(Stage, podRough) F(Stage, podAt_) F(Stage, houseBody_) F(Stage, shellN_) F(Stage, shakeTo) F(Stage, shakeP) F(Stage, shakeV) F(Stage, shakeA)
    F(Stage, phys) F(Stage, fluids) F(Stage, misdeeds) F(Stage, ownHeads) F(Stage, rng) F(Stage, why) F(Stage, age) F(Stage, dark) F(Stage, time) F(Stage, day)
    F(Stage, eye) F(Stage, wall) F(Stage, belt) F(Stage, beltSpeed) F(Stage, exitDir) F(Stage, lo) F(Stage, hi) F(Stage, events_) F(Stage, whiffs_) F(Stage, whiffId_)
    F(Stage, winds) F(Stage, puddles) F(Stage, denied) F(Stage, noses) F(Stage, wets) F(Stage, falls_) F(Stage, outbursts_) F(Stage, feasted_) F(Stage, freed_)
    F(Stage, copied_) F(Stage, faded_) F(Stage, dreams_) F(Stage, council) F(Stage, parley) F(Stage, plans) F(Stage, communes) F(Stage, communeId_) F(Stage, communeT_)
    F(Stage, foundT_) F(Stage, agreed_) F(Stage, councils_) F(Stage, broken_) F(Stage, wishes_) F(Stage, settled_) F(Stage, parties_) F(Stage, together_)
    F(Stage, ayes_) F(Stage, promises_) F(Stage, begun_) F(Stage, asked_) F(Stage, toldOf_) F(Stage, admitted_) F(Stage, refused_) F(Stage, thrownOut_)
    F(Stage, outcasts_) F(Stage, meetings_) F(Stage, missedIt_) F(Stage, successions_) F(Stage, dissolved_) F(Stage, spread_) F(Stage, pleads_) F(Stage, takenBack_)
    F(Stage, rovers) F(Stage, watcher) F(Stage, cars) F(Stage, folk) F(Stage, players) F(Stage, keepers) F(Stage, sellT) F(Stage, mishap) F(Stage, ball)
    F(Stage, sunHour) F(Stage, gaze) F(Stage, lights) F(Stage, beasts) F(Stage, beastId_) F(Stage, beastTurn_) F(Stage, trips_) F(Stage, solo_) F(Stage, detours_)
    F(Stage, lostHold_) F(Stage, homecomings_) F(Stage, reached_) F(Stage, strayed_) F(Stage, drains_) F(Stage, climbed_) F(Stage, scaled_) F(Stage, fallen_)
    F(Stage, run_) F(Stage, hunted_) F(Stage, starved_) F(Stage, born_) F(Stage, repelled_) F(Stage, bitten_) F(Stage, ticks_) F(Stage, grabbed_) F(Stage, survived_)
    F(Stage, attacks_) F(Stage, predators) F(Stage, hunters) F(Stage, hunterT_) F(Stage, uproar) F(Stage, alarms_) F(Stage, stood_) F(Stage, abandoned_)
    F(Stage, pulled_) F(Stage, slain_) F(Stage, poisoned_) F(Stage, hunts_) F(Stage, shaken_) F(Stage, dragged_) F(Stage, eaten_) F(Stage, blows_) F(Stage, ate_)
    F(Stage, saved_) F(Stage, server) F(Stage, storm) F(Stage, held_) F(Stage, stings) F(Stage, storms_) F(Stage, rescued_) F(Stage, argued_) F(Stage, refusedHelp_)
    F(Stage, coups_) F(Stage, conscripts_) F(Stage, applied_) F(Stage, afar_) F(Stage, m_free_) F(Stage, takings_) F(Stage, returned_) F(Stage, guardedDead_)
    F(Stage, robbedDead_) F(Stage, kept_) F(Stage, tokens_) F(Stage, tookOf_) F(Stage, communions_) F(Stage, rites_) F(Stage, hauled_) F(Stage, crews) F(Stage, teams)
    F(Stage, crewDue_) F(Stage, votes_) F(Stage, crewT_) F(Stage, teamT_) F(Stage, founded_) F(Stage, doings_) F(Stage, crewBeats_) F(Stage, crowns_) F(Stage, meals_)
    F(Stage, scolded_) F(Stage, offered_) F(Stage, extorted_) F(Stage, oaths_) F(Stage, honoured_) F(Stage, expelled_) F(Stage, joined_) F(Stage, marches_)
    F(Stage, musters_) F(Stage, orders_) F(Stage, tasksDone_) F(Stage, refusals_) F(Stage, rescues_) F(Stage, failed_) F(Stage, called_) F(Stage, addressT_)
    F(Stage, clockOf) F(Stage, addressed_) F(Stage, reasonsTold_) F(Stage, answeredHim_) F(Stage, turfDue_) F(Stage, lostTurf) F(Stage, retakes_) F(Stage, won_)
    F(Stage, marked_) F(Stage, guests_) F(Stage, trespasses_) F(Stage, evictions_) F(Stage, presents_) F(Stage, left_) F(Stage, sentenceT_) F(Stage, mouldT_)
    F(Stage, dug_) F(Stage, signWait_) F(Stage, signGone_) F(Stage, signer_) F(Stage, signOn_) F(Stage, risings_) F(Stage, signals_) F(Stage, clears_) F(Stage, returns_)
    F(Stage, taught_) F(Stage, lores_) F(Stage, trials_) F(Stage, verdicts_) F(Stage, wrongs_) F(Stage, informed_) F(Stage, paybacks_) F(Stage, swindles_)
    F(Stage, odd_) F(Stage, pets_) F(Stage, guarded_) F(Stage, fed_) F(Stage, snared_) F(Stage, shields_) F(Stage, steps_) F(Stage, pillows_) F(Stage, made_)
    F(Stage, fusions_) F(Stage, torn_) F(Stage, moulded_) F(Stage, cares_) F(Stage, notices) F(Stage, warned_) F(Stage, shared_) F(Stage, throes_) F(Stage, writhes_)
    F(Stage, spasms_) F(Stage, implored_) F(Stage, sworn_) F(Stage, oathKept_) F(Stage, oathBroken_) F(Stage, wailed_) F(Stage, jeered_) F(Stage, worried_)
    F(Stage, defended_) F(Stage, hated_) F(Stage, hid_) F(Stage, kindled_) F(Stage, aches_) F(Stage, dreads_) F(Stage, froze_) F(Stage, broke_) F(Stage, ebbed_)
    F(Stage, swallowed_) F(Stage, hushed_) F(Stage, voicing_) F(Stage, minded_) F(Stage, gagged_) F(Stage, taken_) F(Stage, spokenTo_) F(Stage, slips) F(Stage, slippage)
    F(Stage, outcries_) F(Stage, fetched_) F(Stage, brought_) F(Stage, gossips_) F(Stage, picked_) F(Stage, saves_) F(Stage, tugs_) F(Stage, reunited_)
    F(Stage, overcame_) F(Stage, joinedIn_) F(Stage, ragsUsed_) F(Stage, padded_) F(Stage, swapped_) F(Stage, robbedFor_) F(Stage, ring_) F(Stage, rings_)
    F(Stage, ringBeats_) F(Stage, named_) F(Stage, misread_) F(Stage, mists_) F(Stage, taints_) F(Stage, handGerm_) F(Stage, plagueT_) F(Stage, sickest_)
    F(Stage, caught_) F(Stage, shuns_) F(Stage, avoided_) F(Stage, nursings_) F(Stage, washed_) F(Stage, gazes_) F(Stage, mutual_) F(Stage, happened) F(Stage, listeners)
    F(Stage, chimes) F(Stage, handed) F(Stage, lessons) F(Stage, musings) F(Stage, uttered) F(Stage, dayT_) F(Stage, dayWas_) F(Stage, handSeen_) F(Stage, handAt_)
    F(Stage, pressed) F(Stage, cryAt_) F(Stage, agreed) F(Stage, kept) F(Stage, broken) F(Stage, woken) F(Stage, focus) F(Stage, menace) F(Stage, menaceR)
    F(Stage, boltT) F(Stage, boxLid) F(Stage, boxAt) F(Stage, boxR) F(Stage, boxFront) F(Stage, boxUp) F(Stage, boarding) F(Stage, lens) F(Stage, deaths)
    F(Stage, court) F(Stage, den) F(Stage, slipped) F(Stage, spider) F(Stage, outage) F(Stage, heat_) F(Stage, stoveP) F(Stage, stoveN) F(Stage, stove)
    F(Stage, spins_) F(Stage, counts) F(Stage, came) F(Stage, impressions_) F(Stage, eyed_) F(Stage, askedAfter_) F(Stage, keptOff_) F(Stage, summoned_)
    F(Stage, eatenWhite) F(Stage, eatenBlack) F(Stage, eatenJunk) F(Stage, later_) F(Stage, answers_) F(Stage, lately_) F(Stage, voicesUp_) F(Stage, chatter_)
    F(Stage, quiet_) F(Stage, own_) F(Stage, targets_) F(Stage, brushes_) F(Stage, convos_) F(Stage, threads) F(Stage, replies_) F(Stage, turnT_) F(Stage, away_)
    F(Stage, tideT_) F(Stage, hidden_) F(Stage, leaked_) F(Stage, mixed_) F(Stage, grave_) F(Stage, paid_) F(Stage, decided_) F(Stage, explained_) F(Stage, excused_)
    F(Stage, claimed_) F(Stage, unsettled_) F(Stage, vented_) F(Stage, rued_) F(Stage, tested_) F(Stage, failed_test_) F(Stage, smeared_) F(Stage, passedOn_)
    F(Stage, denied_) F(Stage, askedWho_) F(Stage, greeted_) F(Stage, alone_) F(Stage, regretted_) F(Stage, confessed_) F(Stage, shunned_) F(Stage, silences_)
    F(Stage, minded_too_) F(Stage, readRight_) F(Stage, readWrong_) F(Stage, astonished_) F(Stage, wonders_) F(Stage, tides_) F(Stage, grasped_) F(Stage, doubted_)
    F(Stage, passed_) F(Stage, farthest_) F(Stage, echoed_) F(Stage, joint_) F(Stage, instead_) F(Stage, unsaid_) F(Stage, shelved_) F(Stage, resumed_)
    F(Stage, parts_) F(Stage, peaces_) F(Stage, bridged_) F(Stage, composed_) F(Stage, swayed_) F(Stage, kinds_) F(Stage, peace_) F(Stage, told_) F(Stage, heard_)
    F(Stage, lived_) F(Stage, truce_) F(Stage, gusts_) F(Stage, swung_) F(Stage, scabs_) F(Stage, lostSight_) F(Stage, podWas_) F(Stage, podV_) F(Stage, shakeWas_)
    F(Stage, shakeWas2_) F(Stage, podWasQ_) F(Stage, podJam_) F(Stage, doorStatic_) F(Stage, roofStatic_) F(Stage, threat_) F(Stage, din_) F(Stage, harm_)
    F(Stage, culprit_) F(Stage, hand_) F(Stage, nextFly_)
}
template <class A> void io(A& a, Camera& v) {
    F(Camera, pos) F(Camera, right) F(Camera, up) F(Camera, fwd) F(Camera, tanX)
}
template <class A> void io(A& a, TilePool& v) {
    F(TilePool, owner) F(TilePool, age) F(TilePool, clock)
}
template <class A> void io(A& a, Touch& v) {
    F(Touch, id) F(Touch, role) F(Touch, button) F(Touch, part) F(Touch, p) F(Touch, p0) F(Touch, last) F(Touch, v) F(Touch, t) F(Touch, travel) F(Touch, fresh)
    F(Touch, up) F(Touch, lost) F(Touch, lifted) F(Touch, kind) F(Touch, target) F(Touch, hit)
}
template <class A> void io(A& a, Held& v) {
    F(Held, kind) F(Held, id) F(Held, finger) F(Held, second) F(Held, zone) F(Held, pattern) F(Held, dist) F(Held, reach) F(Held, t) F(Held, ml) F(Held, at)
    F(Held, vel) F(Held, grip) F(Held, aside) F(Held, q) F(Held, stuck) F(Held, close) F(Held, hope) F(Held, raise) F(Held, mode) F(Held, side) F(Held, b0)
    F(Held, axis) F(Held, gap0) F(Held, gap) F(Held, force) F(Held, holdT) F(Held, breakT) F(Held, creakT) F(Held, feelT) F(Held, jerk) F(Held, rub) F(Held, turnT)
    F(Held, shakeT) F(Held, dir) F(Held, turns) F(Held, q0) F(Held, roll) F(Held, pitch)
}
template <class A> void io(A& a, Snip& v) {
    F(Snip, id) F(Snip, arm) F(Snip, at) F(Snip, n) F(Snip, f) F(Snip, u) F(Snip, spot) F(Snip, d) F(Snip, half) F(Snip, from) F(Snip, need) F(Snip, deep)
    F(Snip, bite) F(Snip, grip) F(Snip, press) F(Snip, feelT) F(Snip, turn) F(Snip, pinned)
}
template <class A> void io(A& a, Game::Gauge& v) {
    F(Game::Gauge, run) F(Game::Gauge, n) F(Game::Gauge, ms) F(Game::Gauge, share) F(Game::Gauge, whole) F(Game::Gauge, cpu) F(Game::Gauge, voice)
}
template <class A> void io(A& a, Earth::Stand& v) {
    F(Earth::Stand, foot) F(Earth::Stand, vy) F(Earth::Stand, air)
}
template <class A> void io(A& a, Game::Hero& v) {
    F(Game::Hero, s) F(Game::Hero, at) F(Game::Hero, k) F(Game::Hero, hop) F(Game::Hero, dip) F(Game::Hero, from) F(Game::Hero, to)
}
template <class A> void io(A& a, Game::Outage& v) {
    F(Game::Outage, left) F(Game::Outage, k) F(Game::Outage, t) F(Game::Outage, risen)
}
template <class A> void io(A& a, Game::Trail& v) {
    F(Game::Trail, p) F(Game::Trail, who)
}
template <class A> void io(A& a, Game::Next& v) {
    F(Game::Next, on) F(Game::Next, phase) F(Game::Next, stay) F(Game::Next, p) F(Game::Next, v)
}
template <class A> void io(A& a, Game::Region& v) {
    F(Game::Region, id) F(Game::Region, x) F(Game::Region, y) F(Game::Region, w) F(Game::Region, h)
}
template <class A> void io(A& a, Game::Slide& v) {
    F(Game::Slide, id) F(Game::Slide, from) F(Game::Slide, to) F(Game::Slide, q0) F(Game::Slide, q1) F(Game::Slide, t) F(Game::Slide, dur) F(Game::Slide, then)
    F(Game::Slide, via) F(Game::Slide, vias)
}
template <class A> void io(A& a, SoundGate::Past& v) {
    F(SoundGate::Past, id) F(SoundGate::Past, gain) F(SoundGate::Past, at)
}
template <class A> void io(A& a, SoundGate& v) {
    F(SoundGate, past_) F(SoundGate, t_)
}
template <class A> void io(A& a, ReelPlan::Shot& v) {
    F(ReelPlan::Shot, scene) F(ReelPlan::Shot, lens) F(ReelPlan::Shot, turn) F(ReelPlan::Shot, cut) F(ReelPlan::Shot, sec) F(ReelPlan::Shot, side) F(ReelPlan::Shot, say)
    F(ReelPlan::Shot, says)
}
template <class A> void io(A& a, ReelPlan& v) {
    F(ReelPlan, theme) F(ReelPlan, tone) F(ReelPlan, pace) F(ReelPlan, door) F(ReelPlan, close) F(ReelPlan, shots)
}
template <class A> void io(A& a, Murmur& v) {
    F(Murmur, text) F(Murmur, clip) F(Murmur, sec)
}
template <class A> void io(A& a, Murmurs& v) {
    F(Murmurs, of)
}
template <class A> void io(A& a, Game::Reel& v) {
    F(Game::Reel, on) F(Game::Reel, who) F(Game::Reel, k) F(Game::Reel, t) F(Game::Reel, after) F(Game::Reel, plan) F(Game::Reel, scenes) F(Game::Reel, film)
    F(Game::Reel, words) F(Game::Reel, said) F(Game::Reel, hush) F(Game::Reel, pitch)
}
template <class A> void io(A& a, Game& v) {
    F(Game, heads) F(Game, soundOn) F(Game, buzzOn) F(Game, money) F(Game, day) F(Game, wage) F(Game, extraTally) F(Game, food) F(Game, drink) F(Game, house)
    F(Game, feeder) F(Game, feederWhite) F(Game, feederBlack) F(Game, jarWhite) F(Game, jarBlack) F(Game, noodles) F(Game, drinks) F(Game, putties) F(Game, leads)
    F(Game, bales) F(Game, mikans) F(Game, cupsN) F(Game, cupsD) F(Game, pod) F(Game, heater) F(Game, heatOn) F(Game, plugged) F(Game, plugP_) F(Game, mop)
    F(Game, soap) F(Game, chips) F(Game, map_) F(Game, needles) F(Game, blades) F(Game, pellets) F(Game, drape) F(Game, camera) F(Game, annex) F(Game, blend)
    F(Game, coats) F(Game, pocket) F(Game, returning) F(Game, parcels) F(Game, tally) F(Game, carton) F(Game, career) F(Game, glove) F(Game, routine) F(Game, auditIn)
    F(Game, abroad) F(Game, shelf) F(Game, lodgers) F(Game, notes) F(Game, outAt) F(Game, larder) F(Game, hunt) F(Game, suspicion) F(Game, clock) F(Game, eye_)
    F(Game, sense) F(Game, hour_) F(Game, due_) F(Game, nextId) F(Game, factory) F(Game, pit) F(Game, home) F(Game, rng) F(Game, why) F(Game, phase) F(Game, saved)
    F(Game, started) F(Game, site_) F(Game, stood_) F(Game, watch_) F(Game, cam) F(Game, tiles) F(Game, touches) F(Game, tool) F(Game, held) F(Game, snip)
    F(Game, paused) F(Game, gauge) F(Game, speed) F(Game, hero_) F(Game, bladeSpot_) F(Game, bladeGrip_) F(Game, tapOn_) F(Game, tapSpeed_) F(Game, tapFrom_)
    F(Game, tapTo_) F(Game, tapOpen_) F(Game, tapOwed_) F(Game, tapT_) F(Game, dark_) F(Game, jam_) F(Game, sore_) F(Game, numb_) F(Game, raw_) F(Game, heldT_)
    F(Game, raidT_) F(Game, raidAt_) F(Game, freed_) F(Game, asked_) F(Game, cameBack_) F(Game, found_) F(Game, trodden_) F(Game, trail_) F(Game, lodgeT_)
    F(Game, lootT_) F(Game, spareT_) F(Game, loot_) F(Game, replay_) F(Game, beam_) F(Game, reach_) F(Game, next_) F(Game, fading_) F(Game, fade_) F(Game, phaseT_)
    F(Game, viewT_) F(Game, shiftT_) F(Game, hand_) F(Game, regions_) F(Game, slides_) F(Game, gate_) F(Game, owed_) F(Game, owedLays_) F(Game, owedClear_)
    F(Game, unseen_) F(Game, owedStep_) F(Game, serial_) F(Game, safe_) F(Game, safeT_) F(Game, landed_) F(Game, getUp_) F(Game, me_) F(Game, vel_) F(Game, body_)
    F(Game, seen_) F(Game, from_) F(Game, back_) F(Game, lookFrom_) F(Game, lookTo_) F(Game, yawV_) F(Game, pitchV_) F(Game, shake_) F(Game, focus_) F(Game, edge_)
    F(Game, look_) F(Game, lookFor_) F(Game, since_) F(Game, zoom_) F(Game, locked_) F(Game, aiming_) F(Game, lean_) F(Game, tapP_) F(Game, walkV_) F(Game, stride_)
    F(Game, room_) F(Game, doorA_) F(Game, doorV_) F(Game, doorWant_) F(Game, heatA_) F(Game, cord_) F(Game, cordV_) F(Game, cordThere_) F(Game, plugT_)
    F(Game, plugAsk_) F(Game, sprayP_) F(Game, sprayQ_) F(Game, sprayZ_) F(Game, sprayShow_) F(Game, squirt_) F(Game, sprayOwed_) F(Game, hissT_) F(Game, bloodCm_)
    F(Game, bloodWas_) F(Game, bloodT_) F(Game, spotless_) F(Game, gaugeShow_) F(Game, bloodAt_) F(Game, mopT_) F(Game, mopWas_) F(Game, reel_) F(Game, ghost_)
    F(Game, rim_) F(Game, ghostAsk_) F(Game, handled_) F(Game, rough_) F(Game, podShown_) F(Game, here_) F(Game, beltRun_) F(Game, spawnT_) F(Game, spun_)
    F(Game, tableRest_) F(Game, boxNudge_) F(Game, onTable_) F(Game, tableStatic_) F(Game, chuteLid_) F(Game, shown_) F(Game, shownT_) F(Game, coinT_) F(Game, glow_)
    F(Game, coin_) F(Game, ram_) F(Game, ramV_) F(Game, lift_) F(Game, liftT_) F(Game, green_) F(Game, amber_) F(Game, red_) F(Game, pitAwake_) F(Game, scrape_)
    F(Game, ramPull_) F(Game, crushed_) F(Game, inPress_) F(Game, inLift_) F(Game, liftFor_) F(Game, liftState_) F(Game, bossWait_) F(Game, bossT_) F(Game, camYaw_)
    F(Game, flicker_) F(Game, flickT_) F(Game, dread_) F(Game, scoldT_) F(Game, stepT_) F(Game, scold_) F(Game, toolAt_) F(Game, toolN_) F(Game, wipeLast_)
    F(Game, jaw_) F(Game, bladeShow_) F(Game, bladeBlood_) F(Game, clothBlood_) F(Game, clothDirt_) F(Game, wipeT_) F(Game, bladeAim_) F(Game, clothLag_)
    F(Game, bladeP_) F(Game, bladeQ_) F(Game, bladeK_) F(Game, wipePatch_) F(Game, toolOn_) F(Game, aim_) F(Game, aimAt_) F(Game, streakA_) F(Game, streakB_)
    F(Game, gunP_) F(Game, gunQ_) F(Game, shotWait_) F(Game, gunKick_) F(Game, gunKickV_) F(Game, streak_) F(Game, gunShow_) F(Game, aimT_) F(Game, triggerT_)
    F(Game, trigger_) F(Game, sweep_) F(Game, doorHint_) F(Game, latchT_) F(Game, autoRoof_) F(Game, hover_) F(Game, latching_) F(Game, mount) F(Game, sheet_)
    F(Game, leap_) F(Game, bags_) F(Game, view_) F(Game, lampsHome_) F(Game, lampsPlant_) F(Game, cart_) F(Game, basket_) F(Game, wrestT_) F(Game, wrestCry_)
    F(Game, pick_) F(Game, shelfOpen_) F(Game, moneyShown_) F(Game, pocketFlash_) F(Game, tremor_) F(Game, twitch_) F(Game, twitchT_) F(Game, washT_) F(Game, stirT_)
    F(Game, stir_) F(Game, hushT_) F(Game, gloveT_) F(Game, auditT_) F(Game, auditAt_) F(Game, blame_) F(Game, praise_) F(Game, tattleT_) F(Game, auditDone_)
    F(Game, scoldYen_)
}
template <class T> constexpr bool PARTLY = false;
template <> inline constexpr bool PARTLY<Feeder> = true;
template <> inline constexpr bool PARTLY<phys::World> = true;
template <> inline constexpr bool PARTLY<Fluids> = true;
template <> inline constexpr bool PARTLY<Target> = true;
template <> inline constexpr bool PARTLY<Stage> = true;
template <> inline constexpr bool PARTLY<Game> = true;
#undef F
}  // namespace state

#if defined(__GLIBCXX__) && defined(__x86_64__)
static_assert(sizeof(Heads) == 104, "Heads has changed: run tools/state/gen.py");
static_assert(sizeof(vec3) == 12, "vec3 has changed: run tools/state/gen.py");
static_assert(sizeof(mind::Memory) == 12, "mind::Memory has changed: run tools/state/gen.py");
static_assert(sizeof(mind::Trace) == 24, "mind::Trace has changed: run tools/state/gen.py");
static_assert(sizeof(mind::Regard) == 24, "mind::Regard has changed: run tools/state/gen.py");
static_assert(sizeof(mind::Annals) == 1176, "mind::Annals has changed: run tools/state/gen.py");
static_assert(sizeof(mind::Trust) == 12, "mind::Trust has changed: run tools/state/gen.py");
static_assert(sizeof(mind::Relation) == 100, "mind::Relation has changed: run tools/state/gen.py");
static_assert(sizeof(mind::Event) == 28, "mind::Event has changed: run tools/state/gen.py");
static_assert(sizeof(mind::Traffic::Episode) == 44, "mind::Traffic::Episode has changed: run tools/state/gen.py");
static_assert(sizeof(mind::Traffic) == 1272, "mind::Traffic has changed: run tools/state/gen.py");
static_assert(sizeof(Rng) == 8, "Rng has changed: run tools/state/gen.py");
static_assert(sizeof(Reason::Mood) == 12, "Reason::Mood has changed: run tools/state/gen.py");
static_assert(sizeof(Reason::Cell) == 20, "Reason::Cell has changed: run tools/state/gen.py");
static_assert(sizeof(Reason::Tried) == 12, "Reason::Tried has changed: run tools/state/gen.py");
static_assert(sizeof(Reason) == 10336, "Reason has changed: run tools/state/gen.py");
static_assert(sizeof(mind::Ordeal) == 16, "mind::Ordeal has changed: run tools/state/gen.py");
static_assert(sizeof(mind::Context) == 96, "mind::Context has changed: run tools/state/gen.py");
static_assert(sizeof(mind::Mind) == 15152, "mind::Mind has changed: run tools/state/gen.py");
static_assert(sizeof(vec4) == 16, "vec4 has changed: run tools/state/gen.py");
static_assert(sizeof(Look) == 68, "Look has changed: run tools/state/gen.py");
static_assert(sizeof(Wound) == 48, "Wound has changed: run tools/state/gen.py");
static_assert(sizeof(Nick) == 40, "Nick has changed: run tools/state/gen.py");
static_assert(sizeof(Hole) == 32, "Hole has changed: run tools/state/gen.py");
static_assert(sizeof(Limb) == 56, "Limb has changed: run tools/state/gen.py");
static_assert(sizeof(Eye) == 16, "Eye has changed: run tools/state/gen.py");
static_assert(sizeof(Band) == 24, "Band has changed: run tools/state/gen.py");
static_assert(sizeof(Dent) == 36, "Dent has changed: run tools/state/gen.py");
static_assert(sizeof(Gash) == 56, "Gash has changed: run tools/state/gen.py");
static_assert(sizeof(Toll) == 36, "Toll has changed: run tools/state/gen.py");
static_assert(sizeof(plague::Health) == 100, "plague::Health has changed: run tools/state/gen.py");
static_assert(sizeof(Sleeve) == 160, "Sleeve has changed: run tools/state/gen.py");
static_assert(sizeof(anat::Body) == 488, "anat::Body has changed: run tools/state/gen.py");
static_assert(sizeof(Eraser) == 17456, "Eraser has changed: run tools/state/gen.py");
static_assert(sizeof(vec2) == 8, "vec2 has changed: run tools/state/gen.py");
static_assert(sizeof(FaceGpu) == 304, "FaceGpu has changed: run tools/state/gen.py");
static_assert(sizeof(body::HandPose) == 72, "body::HandPose has changed: run tools/state/gen.py");
static_assert(sizeof(Mouth) == 12, "Mouth has changed: run tools/state/gen.py");
static_assert(sizeof(Anim) == 992, "Anim has changed: run tools/state/gen.py");
static_assert(sizeof(Glimpse) == 120, "Glimpse has changed: run tools/state/gen.py");
static_assert(sizeof(Reads) == 88, "Reads has changed: run tools/state/gen.py");
static_assert(sizeof(Actor::Gasp) == 12, "Actor::Gasp has changed: run tools/state/gen.py");
static_assert(sizeof(Ways::Choice) == 12, "Ways::Choice has changed: run tools/state/gen.py");
static_assert(sizeof(Ways::Smear) == 12, "Ways::Smear has changed: run tools/state/gen.py");
static_assert(sizeof(Ways::Bears) == 12, "Ways::Bears has changed: run tools/state/gen.py");
static_assert(sizeof(Ways::Custom) == 24, "Ways::Custom has changed: run tools/state/gen.py");
static_assert(sizeof(Ways::Regret) == 28, "Ways::Regret has changed: run tools/state/gen.py");
static_assert(sizeof(Ways) == 208, "Ways has changed: run tools/state/gen.py");
static_assert(sizeof(heart::Heart) == 112, "heart::Heart has changed: run tools/state/gen.py");
static_assert(sizeof(Actor::Voiced) == 16, "Actor::Voiced has changed: run tools/state/gen.py");
static_assert(sizeof(life::Tiding) == 60, "life::Tiding has changed: run tools/state/gen.py");
static_assert(sizeof(Order) == 64, "Order has changed: run tools/state/gen.py");
static_assert(sizeof(Actor::Was) == 16, "Actor::Was has changed: run tools/state/gen.py");
static_assert(sizeof(Actor::Told) == 32, "Actor::Told has changed: run tools/state/gen.py");
static_assert(sizeof(will::Plan) == 24, "will::Plan has changed: run tools/state/gen.py");
static_assert(sizeof(will::Yearning) == 108, "will::Yearning has changed: run tools/state/gen.py");
static_assert(sizeof(will::Insight) == 44, "will::Insight has changed: run tools/state/gen.py");
static_assert(sizeof(will::Errand) == 20, "will::Errand has changed: run tools/state/gen.py");
static_assert(sizeof(will::Wants) == 152, "will::Wants has changed: run tools/state/gen.py");
static_assert(sizeof(will::Lesson) == 16, "will::Lesson has changed: run tools/state/gen.py");
static_assert(sizeof(will::Skill) == 24, "will::Skill has changed: run tools/state/gen.py");
static_assert(sizeof(will::Offer) == 96, "will::Offer has changed: run tools/state/gen.py");
static_assert(sizeof(will::Will) == 3808, "will::Will has changed: run tools/state/gen.py");
static_assert(sizeof(quat) == 16, "quat has changed: run tools/state/gen.py");
static_assert(sizeof(Guide) == 72, "Guide has changed: run tools/state/gen.py");
static_assert(sizeof(Gait) == 192, "Gait has changed: run tools/state/gen.py");
static_assert(sizeof(Loss) == 28, "Loss has changed: run tools/state/gen.py");
static_assert(sizeof(Turf) == 40, "Turf has changed: run tools/state/gen.py");
static_assert(sizeof(Ken) == 64, "Ken has changed: run tools/state/gen.py");
static_assert(sizeof(Pact) == 52, "Pact has changed: run tools/state/gen.py");
static_assert(sizeof(Actor::Blow) == 20, "Actor::Blow has changed: run tools/state/gen.py");
static_assert(sizeof(Moment::Cast) == 8, "Moment::Cast has changed: run tools/state/gen.py");
static_assert(sizeof(Moment) == 136, "Moment has changed: run tools/state/gen.py");
static_assert(sizeof(Portrait) == 32, "Portrait has changed: run tools/state/gen.py");
static_assert(sizeof(Actor::Still) == 40, "Actor::Still has changed: run tools/state/gen.py");
static_assert(sizeof(Actor::Stir) == 16, "Actor::Stir has changed: run tools/state/gen.py");
static_assert(sizeof(Actor::Path) == 36, "Actor::Path has changed: run tools/state/gen.py");
static_assert(sizeof(Actor::Did) == 16, "Actor::Did has changed: run tools/state/gen.py");
static_assert(sizeof(Actor::Sight) == 16, "Actor::Sight has changed: run tools/state/gen.py");
static_assert(sizeof(Actor::Been) == 24, "Actor::Been has changed: run tools/state/gen.py");
static_assert(sizeof(Actor::Spoke) == 16, "Actor::Spoke has changed: run tools/state/gen.py");
static_assert(sizeof(Actor::Mouthed) == 16, "Actor::Mouthed has changed: run tools/state/gen.py");
static_assert(sizeof(Tale) == 16, "Tale has changed: run tools/state/gen.py");
static_assert(sizeof(Actor::Spin) == 28, "Actor::Spin has changed: run tools/state/gen.py");
static_assert(sizeof(Actor::Lost) == 24, "Actor::Lost has changed: run tools/state/gen.py");
static_assert(sizeof(Actor::Fetch) == 12, "Actor::Fetch has changed: run tools/state/gen.py");
static_assert(sizeof(Actor::Rescue) == 48, "Actor::Rescue has changed: run tools/state/gen.py");
static_assert(sizeof(Actor::Agony) == 92, "Actor::Agony has changed: run tools/state/gen.py");
static_assert(sizeof(Actor::Bare) == 80, "Actor::Bare has changed: run tools/state/gen.py");
static_assert(sizeof(Oath) == 16, "Oath has changed: run tools/state/gen.py");
static_assert(sizeof(life::Squalor) == 36, "life::Squalor has changed: run tools/state/gen.py");
static_assert(sizeof(life::Dear) == 84, "life::Dear has changed: run tools/state/gen.py");
static_assert(sizeof(life::Keep) == 48, "life::Keep has changed: run tools/state/gen.py");
static_assert(sizeof(life::Known) == 32, "life::Known has changed: run tools/state/gen.py");
static_assert(sizeof(life::Atlas) == 32, "life::Atlas has changed: run tools/state/gen.py");
static_assert(sizeof(life::Aims) == 44, "life::Aims has changed: run tools/state/gen.py");
static_assert(sizeof(life::Tour) == 104, "life::Tour has changed: run tools/state/gen.py");
static_assert(sizeof(Severed) == 1248, "Severed has changed: run tools/state/gen.py");
static_assert(sizeof(Bit) == 1304, "Bit has changed: run tools/state/gen.py");
static_assert(sizeof(Loose) == 216, "Loose has changed: run tools/state/gen.py");
static_assert(sizeof(EraserGpu) == 1328, "EraserGpu has changed: run tools/state/gen.py");
static_assert(sizeof(ArmGpu) == 176, "ArmGpu has changed: run tools/state/gen.py");
static_assert(sizeof(Actor) == 31592, "Actor has changed: run tools/state/gen.py");
static_assert(sizeof(Parcel) == 72, "Parcel has changed: run tools/state/gen.py");
static_assert(sizeof(Tally) == 60, "Tally has changed: run tools/state/gen.py");
static_assert(sizeof(Carton) == 20, "Carton has changed: run tools/state/gen.py");
static_assert(sizeof(Career) == 64, "Career has changed: run tools/state/gen.py");
static_assert(sizeof(Abroad) == 24, "Abroad has changed: run tools/state/gen.py");
static_assert(sizeof(Listing) == 32, "Listing has changed: run tools/state/gen.py");
static_assert(sizeof(Note) == 12, "Note has changed: run tools/state/gen.py");
static_assert(sizeof(Viewpoint) == 20, "Viewpoint has changed: run tools/state/gen.py");
static_assert(sizeof(Fly) == 108, "Fly has changed: run tools/state/gen.py");
static_assert(sizeof(Crumbs) == 44, "Crumbs has changed: run tools/state/gen.py");
static_assert(sizeof(Thing) == 72, "Thing has changed: run tools/state/gen.py");
static_assert(sizeof(Cage) == 36, "Cage has changed: run tools/state/gen.py");
static_assert(sizeof(Feeder) == 40, "Feeder has changed: run tools/state/gen.py");
static_assert(sizeof(Ladder) == 8, "Ladder has changed: run tools/state/gen.py");
static_assert(sizeof(TankPlan) == 48, "TankPlan has changed: run tools/state/gen.py");
static_assert(sizeof(phys::Body) == 236, "phys::Body has changed: run tools/state/gen.py");
static_assert(sizeof(mat3) == 36, "mat3 has changed: run tools/state/gen.py");
static_assert(sizeof(phys::Static) == 180, "phys::Static has changed: run tools/state/gen.py");
static_assert(sizeof(phys::Hit) == 44, "phys::Hit has changed: run tools/state/gen.py");
static_assert(sizeof(phys::World::Touch) == 20, "phys::World::Touch has changed: run tools/state/gen.py");
static_assert(sizeof(phys::World::Contact) == 76, "phys::World::Contact has changed: run tools/state/gen.py");
static_assert(sizeof(phys::World::Manifold) == 684, "phys::World::Manifold has changed: run tools/state/gen.py");
static_assert(sizeof(phys::World) == 504, "phys::World has changed: run tools/state/gen.py");
static_assert(sizeof(Drop) == 56, "Drop has changed: run tools/state/gen.py");
static_assert(sizeof(Puff) == 56, "Puff has changed: run tools/state/gen.py");
static_assert(sizeof(Patch) == 4668, "Patch has changed: run tools/state/gen.py");
static_assert(sizeof(Splat) == 48, "Splat has changed: run tools/state/gen.py");
static_assert(sizeof(Lay) == 88, "Lay has changed: run tools/state/gen.py");
static_assert(sizeof(Fluids::Landing) == 32, "Fluids::Landing has changed: run tools/state/gen.py");
static_assert(sizeof(Fluids::Spot) == 36, "Fluids::Spot has changed: run tools/state/gen.py");
static_assert(sizeof(Fluids::Rill) == 132, "Fluids::Rill has changed: run tools/state/gen.py");
static_assert(sizeof(Fluids::Streak) == 56, "Fluids::Streak has changed: run tools/state/gen.py");
static_assert(sizeof(Fluids::Pool) == 36, "Fluids::Pool has changed: run tools/state/gen.py");
static_assert(sizeof(Fluids::Trace) == 20, "Fluids::Trace has changed: run tools/state/gen.py");
static_assert(sizeof(Fluids) == 592, "Fluids has changed: run tools/state/gen.py");
static_assert(sizeof(Misdeed) == 20, "Misdeed has changed: run tools/state/gen.py");
static_assert(sizeof(Happening) == 24, "Happening has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Whiff) == 32, "Stage::Whiff has changed: run tools/state/gen.py");
static_assert(sizeof(life::Wet) == 24, "life::Wet has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Dreams) == 188, "Stage::Dreams has changed: run tools/state/gen.py");
static_assert(sizeof(life::Board::Voice) == 72, "life::Board::Voice has changed: run tools/state/gen.py");
static_assert(sizeof(life::Board::Task) == 28, "life::Board::Task has changed: run tools/state/gen.py");
static_assert(sizeof(life::Board) == 96, "life::Board has changed: run tools/state/gen.py");
static_assert(sizeof(Council) == 168, "Council has changed: run tools/state/gen.py");
static_assert(sizeof(Parley) == 24, "Parley has changed: run tools/state/gen.py");
static_assert(sizeof(life::Commune::Mate) == 12, "life::Commune::Mate has changed: run tools/state/gen.py");
static_assert(sizeof(life::Minutes) == 80, "life::Minutes has changed: run tools/state/gen.py");
static_assert(sizeof(life::War::Man) == 8, "life::War::Man has changed: run tools/state/gen.py");
static_assert(sizeof(life::War) == 104, "life::War has changed: run tools/state/gen.py");
static_assert(sizeof(life::Commune) == 256, "life::Commune has changed: run tools/state/gen.py");
static_assert(sizeof(Car) == 72, "Car has changed: run tools/state/gen.py");
static_assert(sizeof(stride::Foot) == 36, "stride::Foot has changed: run tools/state/gen.py");
static_assert(sizeof(stride::Walk) == 136, "stride::Walk has changed: run tools/state/gen.py");
static_assert(sizeof(Folk) == 220, "Folk has changed: run tools/state/gen.py");
static_assert(sizeof(Mishap) == 36, "Mishap has changed: run tools/state/gen.py");
static_assert(sizeof(Ball) == 48, "Ball has changed: run tools/state/gen.py");
static_assert(sizeof(life::Beast) == 104, "life::Beast has changed: run tools/state/gen.py");
static_assert(sizeof(Server::Drop) == 32, "Server::Drop has changed: run tools/state/gen.py");
static_assert(sizeof(Server) == 104, "Server has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Storm) == 96, "Stage::Storm has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Held) == 12, "Stage::Held has changed: run tools/state/gen.py");
static_assert(sizeof(Crew) == 96, "Crew has changed: run tools/state/gen.py");
static_assert(sizeof(Team::Hand_) == 12, "Team::Hand_ has changed: run tools/state/gen.py");
static_assert(sizeof(Team) == 56, "Team has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Cue_) == 28, "Stage::Cue_ has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Reply) == 16, "Stage::Reply has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Slips) == 28, "Stage::Slips has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Ring::Due) == 16, "Stage::Ring::Due has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Ring) == 104, "Stage::Ring has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Mist) == 40, "Stage::Mist has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Taint) == 20, "Stage::Taint has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Court) == 80, "Stage::Court has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Den) == 32, "Stage::Den has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Spider::Prey) == 20, "Stage::Spider::Prey has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Spider) == 104, "Stage::Spider has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Later) == 36, "Stage::Later has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Answer) == 28, "Stage::Answer has changed: run tools/state/gen.py");
static_assert(sizeof(phys::Box) == 60, "phys::Box has changed: run tools/state/gen.py");
static_assert(sizeof(Target) == 88, "Target has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Brush) == 24, "Stage::Brush has changed: run tools/state/gen.py");
static_assert(sizeof(Line) == 24, "Line has changed: run tools/state/gen.py");
static_assert(sizeof(Convo) == 432, "Convo has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Thread) == 436, "Stage::Thread has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Repartee) == 44, "Stage::Repartee has changed: run tools/state/gen.py");
static_assert(sizeof(Stage::Gust) == 36, "Stage::Gust has changed: run tools/state/gen.py");
static_assert(sizeof(Hand) == 36, "Hand has changed: run tools/state/gen.py");
static_assert(sizeof(Stage) == 22200, "Stage has changed: run tools/state/gen.py");
static_assert(sizeof(Camera) == 52, "Camera has changed: run tools/state/gen.py");
static_assert(sizeof(TilePool) == 804, "TilePool has changed: run tools/state/gen.py");
static_assert(sizeof(Touch) == 80, "Touch has changed: run tools/state/gen.py");
static_assert(sizeof(Held) == 224, "Held has changed: run tools/state/gen.py");
static_assert(sizeof(Snip) == 104, "Snip has changed: run tools/state/gen.py");
static_assert(sizeof(Game::Gauge) == 160, "Game::Gauge has changed: run tools/state/gen.py");
static_assert(sizeof(Earth::Stand) == 20, "Earth::Stand has changed: run tools/state/gen.py");
static_assert(sizeof(Game::Hero) == 60, "Game::Hero has changed: run tools/state/gen.py");
static_assert(sizeof(Game::Outage) == 16, "Game::Outage has changed: run tools/state/gen.py");
static_assert(sizeof(Game::Trail) == 16, "Game::Trail has changed: run tools/state/gen.py");
static_assert(sizeof(Game::Next) == 5, "Game::Next has changed: run tools/state/gen.py");
static_assert(sizeof(Game::Region) == 20, "Game::Region has changed: run tools/state/gen.py");
static_assert(sizeof(Game::Slide) == 100, "Game::Slide has changed: run tools/state/gen.py");
static_assert(sizeof(SoundGate::Past) == 16, "SoundGate::Past has changed: run tools/state/gen.py");
static_assert(sizeof(SoundGate) == 32, "SoundGate has changed: run tools/state/gen.py");
static_assert(sizeof(ReelPlan::Shot) == 32, "ReelPlan::Shot has changed: run tools/state/gen.py");
static_assert(sizeof(ReelPlan) == 32, "ReelPlan has changed: run tools/state/gen.py");
static_assert(sizeof(Murmur) == 40, "Murmur has changed: run tools/state/gen.py");
static_assert(sizeof(Murmurs) == 120, "Murmurs has changed: run tools/state/gen.py");
static_assert(sizeof(Game::Reel) == 144, "Game::Reel has changed: run tools/state/gen.py");
static_assert(sizeof(Game) == 83136, "Game has changed: run tools/state/gen.py");
#endif
