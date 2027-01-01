#include "sim/mind.h"

namespace mind {

// type, threat, hurt, shame, disgust, loss, insult, gain, ship, social, novelty, arousal, dwell, rank, cue, outcome, refractory, reflex
static const Appraisal TABLE[] = {
    {S_NONE, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, -1, 0, false},
    {S_HAND_NEAR, .34f, 0, 0, 0, 0, 0, 0, 0, 0, .3f, .35f, .5f, 1, C_HAND, -1, 1.6f, false},
    {S_TOUCH, .18f, 0, .05f, .05f, 0, .05f, 0, 0, .1f, .2f, .25f, .4f, 1, C_HAND, -1, .8f, false},
    {S_GRAB, .48f, .02f, .05f, 0, 0, .15f, 0, 0, 0, .3f, .6f, .6f, 2, C_HAND, -1, 1.5f, false},
    {S_LIFT, .40f, 0, 0, 0, 0, .05f, 0, 0, 0, .3f, .5f, .5f, 1, C_LIFTED, -1, 1.5f, false},
    {S_STROKE, 0, 0, .12f, 0, 0, 0, .30f, 0, .35f, .1f, .1f, .8f, 1, C_STROKE, O_CARE, .6f, false},
    {S_POKE, .20f, .06f, .05f, 0, 0, .35f, 0, 0, 0, .2f, .35f, .4f, 1, C_HAND, -1, .5f, true},
    {S_SQUEEZE, .45f, .25f, .05f, 0, 0, .25f, 0, 0, 0, .2f, .6f, .5f, 2, C_HAND, O_PAIN, .5f, true},
    {S_SHAKE, .42f, .05f, 0, .1f, 0, .35f, 0, 0, 0, .2f, .7f, .5f, 2, C_LIFTED, -1, .7f, false},
    {S_RELEASED, 0, 0, 0, 0, 0, 0, .15f, 0, 0, .1f, .1f, .3f, 1, -1, -1, 1, false},
    {S_THROWN, .90f, 0, 0, 0, 0, .40f, 0, 0, 0, .6f, 1, .5f, 3, C_LIFTED, O_PAIN, .4f, true},
    {S_IMPACT, .55f, .55f, 0, 0, 0, .35f, 0, 0, 0, .5f, .9f, .6f, 3, -1, O_PAIN, .15f, true},
    {S_FALL, .55f, .20f, .1f, 0, 0, .1f, 0, 0, 0, .5f, .7f, .5f, 2, -1, -1, .4f, true},
    {S_TOPPLED, .30f, .05f, .25f, .1f, 0, .1f, 0, 0, 0, .3f, .4f, .8f, 2, -1, -1, 2, false},
    {S_STRETCH, .75f, .45f, 0, 0, 0, .20f, 0, 0, 0, .3f, .9f, .4f, 3, C_TWO_FINGERS, O_PAIN, .25f, true},
    {S_TEAR, 1, 1, .1f, .2f, .8f, .5f, 0, 0, 0, .7f, 1, 1.4f, 3, C_TWO_FINGERS, O_PAIN, .2f, true},
    {S_CUT, 1, 1, .1f, .2f, .9f, .6f, 0, 0, 0, .7f, 1, 1.4f, 3, C_SCISSORS, O_PAIN, .2f, true},
    {S_SLEEVE_TUG, .22f, 0, .70f, 0, .1f, .5f, 0, 0, 0, .3f, .7f, .6f, 2, C_SLEEVE, O_SHAME, .5f, false},
    {S_SLEEVE_OFF, .18f, 0, 1, .1f, .3f, .7f, 0, 0, 0, .5f, .8f, 1.6f, 3, C_SLEEVE, O_SHAME, 1, false},
    {S_SLEEVE_ON, 0, 0, .15f, 0, 0, 0, .55f, 0, .1f, .2f, .3f, .8f, 2, C_SLEEVE, O_CARE, 1, false},
    {S_RUBBED, .55f, .45f, .1f, .25f, .3f, .4f, 0, 0, 0, .3f, .8f, .5f, 3, C_HAND, O_PAIN, .3f, true},
    {S_KNIFE_NEAR, .90f, 0, 0, 0, 0, .1f, 0, 0, 0, .4f, .9f, .8f, 3, C_KNIFE, -1, 1, false},
    {S_KNIFE_CUT, .95f, .8f, 0, .1f, .5f, .5f, 0, 0, 0, .5f, 1, 1, 3, C_KNIFE, O_PAIN, .2f, true},
    {S_WIPED, .05f, .02f, .15f, -.5f, 0, 0, .40f, .1f, .2f, .1f, .15f, .6f, 1, C_CLOTH, O_CARE, .5f, false},
    {S_POCKETED, .45f, 0, 0, .15f, .1f, .1f, .05f, 0, 0, .9f, .7f, 1.2f, 2, C_DARK, -1, 3, false},
    {S_PASSED, 0, 0, 0, 0, 0, 0, .55f, .70f, .1f, .4f, .5f, 1.2f, 2, -1, O_SHIP, 1, false},
    {S_BOXED, 0, 0, 0, 0, 0, 0, .90f, 1, .1f, .6f, .8f, 1.8f, 3, C_BOX, O_SHIP, 1, false},
    {S_SEALED, .05f, 0, 0, 0, 0, 0, 1, 1, .2f, .5f, .8f, 1.5f, 3, C_BOX, O_SHIP, 1, false},
    {S_SHIP_HINT, 0, 0, 0, 0, 0, 0, .35f, .60f, 0, .3f, .4f, .9f, 1, C_BOX, -1, 2.2f, false},
    {S_NOT_CHOSEN, .45f, 0, .15f, 0, .85f, .6f, 0, -.8f, 0, .5f, .7f, 1.6f, 3, C_BOX, O_PIT, 2, false},
    {S_CHUTE_NEAR, .85f, 0, 0, .3f, .4f, .3f, 0, -.8f, 0, .3f, .9f, .7f, 3, C_CHUTE, -1, .9f, false},
    {S_CHUTE_DROP, 1, .05f, 0, .4f, 1, .6f, 0, -1, 0, .7f, 1, 1, 3, C_CHUTE, O_PIT, 1, false},
    {S_PIT_ARRIVE, .75f, .1f, .1f, .8f, 1, .6f, 0, -1, -.1f, .9f, .9f, 2.4f, 3, -1, O_PIT, 4, false},
    {S_PRESS_NEAR, .94f, 0, 0, .2f, .35f, .3f, 0, -.65f, 0, .4f, 1, .8f, 3, C_PRESS, -1, .8f, false},
    {S_PRESSED, 1, 1, 0, .2f, 1, .4f, 0, -1, 0, .6f, 1, 1, 3, C_PRESS, O_PAIN, .2f, true},
    {S_LIFT_NEAR, .10f, 0, 0, 0, 0, 0, .45f, .75f, 0, .4f, .6f, .9f, 2, C_GATE, -1, 1.5f, false},
    {S_LIFT_ACCEPT, 0, 0, 0, 0, 0, 0, 1, 1, .1f, .7f, .9f, 2, 3, C_GATE, O_SHIP, 1, false},
    {S_LIFT_REJECT, .35f, .1f, .35f, 0, .95f, .85f, 0, -.9f, 0, .7f, .9f, 1.8f, 3, C_GATE, O_PIT, 1, false},
    {S_SCISSORS_SEEN, .62f, 0, 0, 0, 0, 0, 0, 0, 0, .4f, .7f, .8f, 2, C_SCISSORS, -1, 1.6f, false},
    {S_SCISSORS_NEAR, 1, 0, 0, .1f, .7f, .1f, 0, -1, 0, .5f, 1, .8f, 3, C_SCISSORS, -1, .7f, false},
    {S_SEE_THROWN, .42f, 0, 0, 0, 0, 0, .05f, 0, 0, .4f, .6f, .8f, 2, -1, -1, 1.2f, false},
    {S_SEE_TORN, .72f, 0, 0, .3f, .05f, 0, 0, 0, 0, .5f, .8f, 1, 2, C_TWO_FINGERS, -1, 1, false},
    {S_SEE_CUT, .92f, 0, 0, .4f, .1f, 0, 0, 0, 0, .6f, .95f, 1.2f, 3, C_SCISSORS, -1, 1, false},
    {S_SEE_DEATH, .90f, 0, 0, .3f, .3f, 0, 0, 0, -.2f, .9f, .9f, 1.6f, 3, -1, -1, 2, false},
    {S_SEE_NAKED, 0, 0, .35f, .1f, 0, 0, .05f, 0, .1f, .5f, .3f, .8f, 1, -1, -1, 6, false},
    {S_SEE_CHOSEN, .05f, 0, 0, 0, .45f, .35f, 0, .1f, 0, .3f, .4f, .9f, 1, C_BOX, -1, 1.5f, false},
    {S_SEE_FED, 0, 0, 0, 0, .2f, .25f, .2f, 0, 0, .3f, .3f, .7f, 1, C_CRUMB, -1, 1.5f, false},
    {S_SEE_CLEANING, 0, 0, 0, -.2f, 0, 0, .35f, .25f, .1f, .4f, .35f, 1, 1, C_CLOTH, -1, 2, false},
    {S_SCREAM, .40f, 0, 0, 0, 0, .05f, 0, 0, 0, .4f, .6f, .5f, 1, C_SCREAM, -1, .9f, false},
    {S_PUNCHED, .35f, .35f, .05f, 0, 0, .85f, 0, 0, -.5f, .4f, .8f, .6f, 3, -1, O_PAIN, .25f, true},
    {S_PUSHED, .25f, .08f, .05f, 0, 0, .60f, 0, 0, -.3f, .3f, .6f, .5f, 2, -1, -1, .5f, false},
    {S_HELPED, 0, 0, .1f, 0, 0, 0, .5f, 0, .9f, .4f, .3f, 1.2f, 2, -1, O_CARE, 3, false},
    {S_COMFORTED, 0, 0, .05f, 0, 0, 0, .35f, 0, .8f, .2f, 0, 1.4f, 1, -1, O_CARE, 3, false},
    {S_MOCKED, 0, 0, .35f, 0, 0, .75f, 0, 0, -.4f, .3f, .5f, .7f, 1, -1, -1, 1.5f, false},
    {S_ROBBED, .1f, 0, 0, 0, .6f, .8f, 0, 0, -.6f, .4f, .7f, .8f, 2, C_CRUMB, -1, 1, false},
    {S_WON_FIGHT, 0, 0, 0, 0, 0, 0, .5f, 0, 0, .3f, .5f, 1, 2, -1, -1, 2, false},
    {S_COMPANY, 0, 0, 0, 0, 0, 0, .05f, 0, .2f, .1f, .05f, .5f, 0, -1, -1, 8, false},
    {S_DIRT, .02f, 0, 0, .60f, 0, .05f, 0, 0, 0, .1f, .2f, .8f, 1, -1, -1, 5, false},
    {S_MOULD, .10f, 0, 0, .85f, 0, .05f, 0, 0, 0, .3f, .3f, .9f, 1, -1, -1, 6, false},
    {S_BLOOD_ON_ME, .30f, 0, 0, .65f, 0, .1f, 0, 0, 0, .4f, .5f, .9f, 2, -1, -1, 3, false},
    {S_CLEANED_PLACE, 0, 0, 0, -.6f, 0, 0, .45f, .25f, 0, .2f, .15f, .9f, 1, C_CLOTH, O_CARE, 2.5f, false},
    {S_DARK, .35f, 0, 0, 0, 0, 0, 0, 0, 0, .3f, .5f, .9f, 1, C_DARK, -1, 4, false},
    {S_NOISE, .32f, 0, 0, 0, 0, .05f, 0, 0, 0, .5f, .6f, .4f, 1, -1, -1, .8f, false},
    {S_MANAGER, .25f, 0, .05f, 0, 0, 0, .1f, .1f, 0, .5f, .4f, 1.2f, 2, -1, -1, 6, false},
    {S_ALONE, .10f, 0, 0, 0, .15f, 0, 0, 0, -.5f, 0, .1f, 1, 0, -1, -1, 10, false},
    {S_NOTHING, 0, 0, 0, 0, 0, 0, 0, 0, 0, -.6f, -.1f, .8f, 0, -1, -1, 8, false},
    {S_FLY_NEAR, .12f, 0, 0, .55f, 0, .25f, 0, 0, 0, .3f, .4f, .4f, 1, C_FLY, -1, .7f, false},
    {S_FLY_PECK, .30f, .30f, 0, .60f, 0, .55f, 0, 0, 0, .3f, .7f, .4f, 2, C_FLY, O_PAIN, .3f, true},
    {S_FLY_KILLED, 0, 0, 0, .1f, 0, -.3f, .45f, 0, 0, .3f, .3f, .9f, 1, C_FLY, -1, 1, false},
    {S_FLY_EATEN, 0, 0, .05f, .5f, 0, -.2f, .25f, 0, 0, .4f, .3f, 1.2f, 2, C_FLY, -1, 2, false},
    {S_CRUMB_SEEN, 0, 0, 0, 0, 0, 0, .45f, 0, 0, .4f, .4f, .8f, 1, C_CRUMB, -1, 1.6f, false},
    {S_ATE_WHITE, 0, 0, 0, -.1f, 0, 0, .90f, 0, .1f, .2f, .3f, 1.2f, 2, C_CRUMB, O_CARE, .8f, false},
    {S_ATE_BLACK, 0, 0, 0, .15f, 0, 0, .50f, 0, .1f, .2f, .25f, 1, 1, C_CRUMB, O_CARE, .8f, false},
    {S_ATE_JUNK, .05f, .1f, 0, .35f, 0, 0, .25f, 0, 0, .7f, .3f, 1.2f, 2, -1, -1, 1, false},
    {S_ATE_SELF, .1f, .3f, 0, 0, .2f, 0, .15f, 0, 0, .1f, .2f, 1.2f, 1, -1, -1, 1, false},
    {S_NAKED, 0, 0, .55f, .05f, .05f, .1f, 0, 0, 0, 0, .3f, .9f, 1, C_SLEEVE, O_SHAME, 5, false},
    {S_PART_LOST, .5f, .3f, .1f, .1f, 1, .3f, 0, -.3f, 0, .6f, .8f, 2, 3, -1, -1, 1, false},
    {S_PART_BINNED, .1f, 0, 0, .2f, 1, .55f, 0, 0, 0, .5f, .6f, 2.4f, 3, -1, -1, 2, false},
    {S_PART_RETURNED, 0, 0, 0, .1f, -.3f, 0, .4f, 0, .2f, .5f, .4f, 1.6f, 2, -1, -1, 2, false},
    {S_WOUND_THROB, .10f, .30f, 0, 0, .05f, 0, 0, 0, 0, 0, .25f, .6f, 1, -1, O_PAIN, 2.5f, false},
    {S_SICK, .15f, .10f, 0, .45f, .05f, 0, 0, 0, 0, .1f, .1f, 1, 1, -1, -1, 7, false},
    {S_AGED, .10f, 0, .05f, 0, .3f, 0, 0, 0, 0, .1f, 0, 1.4f, 1, -1, -1, 20, false},
    {S_HOME, .20f, 0, 0, -.3f, 0, 0, .35f, -.1f, 0, .9f, .5f, 2.4f, 3, -1, -1, 5, false},
    {S_SLEEP, 0, 0, 0, 0, 0, 0, .2f, 0, 0, 0, -.5f, 1, 0, -1, -1, 5, false},
    {S_ESCAPED, .25f, 0, 0, 0, 0, 0, .5f, -.2f, 0, .9f, .9f, 1.6f, 3, -1, -1, 3, false},
    {S_TALKED, 0, 0, 0, 0, 0, 0, .16f, 0, .6f, .25f, .05f, .9f, 1, -1, -1, 1, false},
    {S_HEARD, .05f, 0, 0, .05f, 0, 0, .05f, 0, .4f, .55f, .15f, 1.1f, 1, -1, -1, 1.5f, false},
    {S_GANG, 0, 0, 0, 0, 0, 0, .35f, 0, .8f, .4f, .3f, 1.2f, 2, -1, -1, 2, false},
    {S_PAID, 0, 0, 0, 0, 0, 0, .55f, 0, .2f, .2f, .25f, 1, 1, -1, -1, 1, false},
    {S_ROOM_GOT, 0, 0, 0, 0, 0, 0, .90f, 0, 0, .4f, .5f, 1.6f, 2, -1, -1, 3, false},
    {S_ROOM_LOST, .20f, 0, .15f, 0, .8f, .75f, 0, 0, -.3f, .2f, .6f, 1.6f, 2, -1, -1, 2, false},
    {S_CANT_CLIMB, .15f, 0, .15f, 0, .55f, .40f, 0, 0, -.1f, 0, .4f, 1.4f, 2, -1, -1, 6, false},
    {S_PLAYED, 0, 0, 0, 0, 0, 0, .45f, 0, .15f, .5f, .35f, 1, 1, -1, -1, 1, false},
    {S_ARMED, .75f, 0, 0, 0, 0, .1f, 0, 0, -.2f, .6f, .8f, 1, 3, C_KNIFE, -1, 2.5f, false},
    {S_GOT_BLADE, 0, 0, 0, 0, 0, 0, .70f, 0, 0, .7f, .6f, 1.4f, 2, -1, -1, 3, false},
    {S_STABBED, 1, 1, 0, .2f, .6f, .75f, 0, 0, -.6f, .7f, 1, 1.2f, 3, C_KNIFE, O_PAIN, .2f, true},
    {S_MEMENTO, 0, 0, 0, 0, .25f, 0, .30f, 0, .3f, .2f, .1f, 1.8f, 2, -1, -1, 3, false},
    {S_GLASS_TAP, .20f, 0, 0, 0, 0, .15f, 0, 0, .05f, .45f, .35f, .6f, 1, C_HAND, -1, 1.6f, false},
    {S_DOOR_OPEN, .10f, 0, 0, 0, 0, 0, .30f, 0, 0, .9f, .5f, 1.6f, 2, -1, -1, 6, false},
    {S_COVERED, .06f, 0, 0, -.1f, 0, 0, .45f, 0, 0, .4f, .05f, 1.4f, 2, -1, O_CARE, 6, false},
    {S_YOUR_TURN, .55f, 0, 0, 0, 0, 0, 0, .1f, 0, .2f, .6f, .9f, 2, C_HAND, -1, 2.5f, false},
    {S_UNSOLD, .50f, 0, .6f, .2f, 1, .9f, 0, -1, -.1f, .8f, .8f, 2.6f, 3, -1, O_PIT, 6, false},
    {S_BLACKOUT, .55f, 0, 0, 0, 0, 0, 0, 0, 0, .8f, .7f, 1.5f, 3, C_DARK, -1, 6, false},
    {S_SHOT, .80f, .62f, 0, 0, .15f, .55f, 0, 0, 0, .6f, 1, .6f, 3, C_GUN, O_PAIN, .2f, true},
    {S_AIMED, .58f, 0, 0, 0, 0, .10f, 0, 0, 0, .4f, .7f, .6f, 2, C_GUN, -1, .9f, false},
    {S_BANG, .46f, 0, 0, 0, 0, .05f, 0, 0, 0, .5f, .85f, .5f, 2, C_GUN, -1, .7f, true},
    {S_PINNED, 1, .55f, .2f, 0, .4f, .55f, 0, -.4f, 0, .8f, 1, 1.6f, 3, -1, O_PAIN, 1, true},
    {S_SEE_CORPSE, .58f, 0, 0, .55f, .15f, 0, 0, -.1f, -.1f, .6f, .6f, 1.4f, 2, -1, -1, 4, false},
    {S_SWEEP, 1, 0, 0, .15f, .6f, .3f, 0, -.8f, 0, .8f, 1, .9f, 3, C_PRESS, -1, .8f, false},
    {S_TRAPPED, .92f, .05f, 0, 0, .3f, 1, 0, -.3f, -.8f, .6f, 1, 1, 3, -1, -1, 1.2f, false},
    {S_NURSED, -.2f, 0, .05f, 0, 0, 0, .40f, 0, 1, .2f, -.1f, 1.4f, 2, -1, O_CARE, 2.5f, false},
    {S_PROMISE, .25f, 0, 0, 0, .9f, 1, 0, -.9f, -.4f, .8f, .8f, 1.8f, 3, C_BOX, O_PIT, 3, false},
    {S_SEE_PROMISE, .25f, 0, 0, 0, .3f, .35f, 0, -.35f, 0, .5f, .4f, 1, 1, -1, -1, 4, false},
    {S_GLOVE, .62f, 0, 0, .35f, 0, 0, 0, -.1f, 0, .4f, .6f, 1.1f, 2, C_HAND, -1, 5, false},
    {S_HUSHED, -.35f, 0, 0, 0, 0, 0, .35f, 0, .3f, 0, -.35f, 1, 1, C_HAND, O_CARE, 1.5f, false},
    {S_ACCUSED, .35f, 0, .35f, 0, .2f, .95f, 0, -.3f, -.6f, .5f, .7f, 1.2f, 2, -1, -1, 3, false},
    {S_BETRAYED, .30f, 0, 0, 0, .8f, 1, 0, 0, -1, .8f, .8f, 1.8f, 3, -1, -1, 4, false},
    {S_JUDGED, .70f, 0, .7f, 0, .3f, .5f, 0, 0, -1, .5f, .7f, 1.6f, 3, -1, -1, 2, false},
    {S_FORGIVEN, -.3f, 0, .1f, 0, 0, 0, .6f, 0, .9f, .3f, -.2f, 1.2f, 2, -1, -1, 4, false},
    {S_FUSED, .35f, 0, .1f, .2f, 0, .1f, 0, 0, .3f, 1, .6f, 2, 3, -1, -1, 10, false},
    {S_PARTED, 0, 0, 0, 0, .7f, 0, 0, 0, -.7f, .4f, .3f, 1.5f, 2, -1, -1, 8, false},
    {S_FORESEEN, .35f, 0, 0, 0, 0, 0, 0, 0, 0, 0, .35f, .6f, 1, -1, -1, 2, false},
    {S_WARNED, .30f, 0, 0, 0, 0, 0, 0, 0, .3f, .4f, .4f, .7f, 1, -1, -1, 3, false},
    {S_EYE_LOST, 1, .95f, .15f, 0, 1, .8f, 0, -.7f, 0, .9f, 1, 2.2f, 3, -1, O_PAIN, 1, true},
    {S_HUMILIATED, .45f, 0, 1, 0, .4f, 1, 0, -.1f, -.8f, .6f, .9f, 2.2f, 3, C_SLEEVE, O_SHAME, 2, false},
    {S_DRESSED_WOUND, -.2f, 0, 0, 0, 0, 0, .45f, 0, .5f, .3f, -.15f, 1.3f, 2, -1, O_CARE, 3, false},
    {S_HUGGED, -.35f, 0, .05f, 0, 0, 0, .5f, 0, 1, .2f, -.2f, 1.6f, 2, -1, O_CARE, 3, false},
    {S_FRIEND_DYING, .65f, 0, 0, 0, .9f, 0, 0, 0, -.2f, .7f, 1, 1.4f, 3, -1, -1, 2, false},
    {S_FRIEND_DEAD, .25f, 0, 0, 0, 1, 0, 0, -.1f, -1, .8f, .7f, 3, 3, -1, -1, 6, false},
    {S_RESCUED, -.5f, 0, 0, 0, 0, 0, .9f, .1f, 1, .5f, .2f, 1.8f, 3, -1, O_CARE, 3, false},
    {S_BURGLED, .1f, 0, .1f, 0, .9f, .8f, 0, 0, -.3f, .5f, .7f, 1.6f, 2, -1, -1, 4, false},
    {S_GIFT, -.2f, 0, 0, 0, 0, 0, .95f, .1f, .6f, .7f, .3f, 1.6f, 2, C_HAND, O_CARE, 2, false},
    {S_GIFT_TAKEN, .35f, 0, .1f, 0, 1, 1, 0, -.1f, -.6f, .5f, .8f, 1.6f, 3, C_HAND, -1, 2, false},
    {S_VACUUM, 1, 0, 0, 0, .3f, .2f, 0, -.5f, 0, .9f, 1, 1.4f, 3, C_PRESS, -1, 1, true},
    {S_VIRUS, .35f, .12f, 0, .35f, 0, 0, 0, -.1f, 0, .2f, .1f, 1, 1, -1, -1, 3, false},
    {S_SEE_FIGHT, .28f, 0, 0, 0, 0, 0, 0, 0, 0, .7f, .4f, .9f, 1, -1, -1, 3, false},
    {S_SEE_BLOOD, .42f, 0, 0, .5f, 0, 0, 0, -.05f, 0, .5f, .5f, 1, 1, -1, -1, 4, false},
    {S_CALMED, -.3f, 0, 0, 0, 0, 0, .25f, 0, .4f, .3f, -.5f, 1.2f, 2, -1, -1, 3, false},
    {S_GUN_DRAWN, .85f, 0, 0, 0, 0, .2f, 0, 0, -.2f, .8f, .9f, 1, 2, C_GUN, -1, 2, false},
    {S_CONSOLED, -.25f, 0, 0, 0, 0, 0, .35f, 0, 1, .2f, -.15f, 1.6f, 2, -1, O_CARE, 3, false},
    {S_KEEPSAKE, 0, 0, 0, 0, .35f, 0, .1f, 0, .2f, .3f, .1f, 2, 2, -1, -1, 8, false},
    {S_WANTS_BOX, 0, 0, 0, 0, 0, 0, .2f, .55f, 0, .3f, .35f, 1, 1, C_BOX, O_SHIP, 4, false},
    {S_BALE_GOT, -.3f, 0, 0, -.2f, 0, 0, 1, 0, .1f, .5f, .3f, 1.5f, 2, -1, -1, 2, false},
    {S_BALE_LOST, .45f, 0, 0, 0, 1, .7f, 0, 0, 0, .7f, .8f, 2.4f, 3, -1, -1, 2, false},
    {S_NEST, -.4f, -.1f, 0, -.2f, 0, 0, .45f, 0, .1f, .1f, 0, .8f, 1, -1, -1, 3, false},
    {S_ATE_MIKAN, -.3f, 0, 0, -.3f, 0, 0, 1, .1f, .1f, .6f, .3f, 1.4f, 2, C_CRUMB, O_CARE, 1, false},
    {S_MIKAN_LOST, .05f, 0, 0, 0, .75f, .55f, 0, 0, 0, .5f, .5f, 2, 2, C_HAND, -1, 2, false},
    {S_BURN, 1, 1, 0, 0, .2f, .2f, 0, -.2f, 0, .4f, 1, .8f, 3, C_HAND, O_PAIN, .4f, true},
    {S_HELD_FAST, .75f, .1f, .1f, 0, 0, .5f, 0, 0, 0, .6f, .8f, 1, 2, -1, -1, 1.5f, false},
    {S_FAMILY, -.4f, 0, 0, 0, 0, 0, 1, 0, 1, .6f, .3f, 2.5f, 2, -1, -1, 5, false},
    {S_STINK, .02f, 0, 0, .34f, 0, .08f, 0, 0, 0, .3f, .3f, .8f, 1, -1, -1, 6, false},
    {S_BLUSH, .05f, 0, .62f, 0, 0, 0, 0, 0, 0, .3f, .4f, 1.4f, 2, -1, O_SHAME, 8, false},
    {S_SICK_NEAR, .20f, 0, 0, .16f, 0, 0, 0, 0, 0, .3f, .25f, .8f, 1, -1, -1, 12, false},
    {S_FEVER, .16f, .10f, 0, .05f, .12f, 0, 0, -.1f, 0, .4f, .2f, 1.4f, 2, -1, O_PAIN, 40, false},
    {S_ORDERED, 0, 0, 0, 0, 0, .04f, .05f, 0, .2f, .3f, .4f, .8f, 1, -1, -1, 4, false},
    {S_RALLIED, -.25f, 0, 0, 0, 0, 0, .34f, .1f, .55f, .3f, .5f, 1.6f, 1, -1, -1, 9, false},
    {S_TRESPASS, .10f, 0, 0, 0, .05f, .34f, 0, 0, 0, .4f, .4f, 1.2f, 2, -1, -1, 9, false},
};
static_assert(sizeof(TABLE) / sizeof(TABLE[0]) == STIM_COUNT);
const Appraisal& appraisal(Stim s) { return TABLE[s < STIM_COUNT ? s : 0]; }

// ---------------------------------------------------------------------------------------------------- traffic
void Traffic::clear() { *this = Traffic{}; }

void Traffic::push(const Event& e, float relevance) {
    if (e.type == S_NONE || e.type >= STIM_COUNT) return;
    const Appraisal& a = appraisal(e.type);
    float s = clampf(e.strength, 0, 1);
    if (!(s > 0) || !std::isfinite(s)) return;
    // Tired of this kind of event: it still registers, only fainter. Vital ones never drop below half.
    float& tired = tired_[e.type];
    float fresh = std::max(1 - tired, a.rank == 3 ? 0.5f : 0.12f);
    float sal = s * fresh * clampf(relevance, 0, 2) * (0.25f + 0.28f * float(a.rank));
    tired = sat(tired + 0.55f * s);
    load_ += 0.10f * s * (0.35f + 0.25f * float(a.rank)) * fresh;
    Episode ep;
    ep.ev = e, ep.ev.strength = s * fresh, ep.salience = sal, ep.dwell = a.dwell;
    if (a.reflex && s > 0.12f) {
        // the body answers at once; at most three reflexes per tick, the strongest win
        int slot = -1;
        for (int i = 0; i < nr_; i++)
            if (reflex_[size_t(i)].ev.type == e.type) slot = i;
        if (slot >= 0) {
            Episode& r = reflex_[size_t(slot)];
            if (sal > r.salience) r = ep;
        } else if (nr_ < 3) reflex_[size_t(nr_++)] = ep;
        else {
            int lo = 0;
            for (int i = 1; i < 3; i++)
                if (reflex_[size_t(i)].salience < reflex_[size_t(lo)].salience) lo = i;
            if (sal > reflex_[size_t(lo)].salience) reflex_[size_t(lo)] = ep;
        }
    }
    // Under strain only threats get through.
    if ((flow_ == Flow::Narrowed || flow_ == Flow::Frozen || flow_ == Flow::Dissociated) && a.rank < 2) {
        debt_ = std::min(debt_ + 0.02f * sal, 3.f);
        return;
    }
    auto merge = [&](Episode& o) {
        o.ev.strength = 1 - (1 - o.ev.strength) * (1 - ep.ev.strength);
        if (sal > o.salience) o.ev.where = e.where, o.ev.source = e.source, o.ev.part = e.part;
        o.salience = std::max(o.salience, sal) + 0.15f * std::min(sal, o.salience);
        o.merged++;
    };
    if (focus_.ev.type == e.type) {
        merge(focus_);
        focus_.dwell = std::max(focus_.dwell, std::min(focus_.age + 0.5f * a.dwell, 3.f));
        return;
    }
    for (int i = 0; i < n_; i++)
        if (q_[size_t(i)].ev.type == e.type) {
            merge(q_[size_t(i)]);
            return;
        }
    if (n_ < QUEUE) {
        q_[size_t(n_++)] = ep;
        return;
    }
    int lo = 0;
    for (int i = 1; i < n_; i++)
        if (q_[size_t(i)].salience < q_[size_t(lo)].salience) lo = i;
    // Whatever does not fit is not lost: it stays behind as strain.
    if (sal > q_[size_t(lo)].salience) std::swap(q_[size_t(lo)], ep);
    debt_ = std::min(debt_ + 0.12f * ep.salience, 3.f);
}

int Traffic::step(float dt, float capacity, Episode* out, float* w) {
    int n = 0;
    capacity = clampf(capacity, 0.15f, 1.5f);
    for (size_t i = 0; i < STIM_COUNT; i++) tired_[i] = std::max(0.f, tired_[i] - dt / std::max(TABLE[i].refractory * 1.8f, 0.2f));
    load_ = std::max(0.f, load_ - dt * (0.55f + 0.5f * load_) * capacity);
    load_ = std::min(load_, 2.5f);

    // Protective states, with hysteresis so that they cannot flicker.
    flowT_ += dt;
    Flow want = flow_;
    switch (flow_) {
        case Flow::Clear: if (load_ > 0.55f) want = Flow::Narrowed; else if (debt_ > 0.9f && load_ < 0.12f && flowT_ > 4) want = Flow::Aftershock; break;
        case Flow::Narrowed: if (load_ > 1.05f && flowT_ > 0.8f) want = Flow::Frozen; else if (load_ < 0.32f && flowT_ > 1.2f) want = Flow::Clear; break;
        case Flow::Frozen: if (load_ > 1.5f && flowT_ > 2.5f) want = Flow::Dissociated; else if (load_ < 0.6f && flowT_ > 1.6f) want = Flow::Narrowed; break;
        case Flow::Dissociated: if (load_ < 0.45f && flowT_ > 5) want = Flow::Aftershock; break;
        case Flow::Aftershock: if ((debt_ < 0.25f && flowT_ > 2) || flowT_ > 14) want = Flow::Clear; break;
    }
    if (want != flow_) flow_ = want, flowT_ = 0;
    debt_ = std::max(0.f, debt_ - dt * (flow_ == Flow::Aftershock ? 0.16f : flow_ == Flow::Clear ? 0.012f : 0.f));

    for (int i = 0; i < nr_ && n < 1; i++) {     // one reflex per tick is felt; the rest goes through the queue anyway
        int hi = 0;
        for (int k = 1; k < nr_; k++)
            if (reflex_[size_t(k)].salience > reflex_[size_t(hi)].salience) hi = k;
        if (reflexCool_ <= 0 || reflex_[size_t(hi)].salience > 0.75f) out[n] = reflex_[size_t(hi)], w[n++] = 0.55f, reflexCool_ = 0.12f;
    }
    nr_ = 0;
    reflexCool_ -= dt;

    // waiting things fade, unless they matter
    for (int i = 0; i < n_;) {
        Episode& e = q_[size_t(i)];
        e.age += dt;
        e.salience -= dt * (0.10f + 0.10f * float(3 - TABLE[e.ev.type].rank));
        if (e.salience <= 0.02f || e.age > 6) {
            q_[size_t(i)] = q_[size_t(--n_)];
            continue;
        }
        i++;
    }
    int hi = -1;
    for (int i = 0; i < n_; i++)
        if (hi < 0 || q_[size_t(i)].salience > q_[size_t(hi)].salience) hi = i;
    bool open = focus_.ev.type == S_NONE;
    if (!open) {
        focus_.age += dt;
        focus_.salience -= dt * 0.35f * std::max(focus_.salience, 0.1f);
        if (focus_.age >= focus_.dwell / std::max(capacity, 0.5f)) open = true, focus_ = Episode{};
    }
    bool frozen = flow_ == Flow::Frozen || flow_ == Flow::Dissociated;
    if (hi >= 0 && n < 3) {
        const Episode& c = q_[size_t(hi)];
        bool take = open || (c.salience > focus_.salience * 1.35f + 0.10f && focus_.age > 0.18f);
        if (frozen && TABLE[c.ev.type].rank < 3) take = false;
        if (take) {
            focus_ = c;
            focus_.age = 0;
            q_[size_t(hi)] = q_[size_t(--n_)];
            out[n] = focus_, w[n++] = frozen ? 0.45f : 1.f;
        } else if (n < 3) {
            // undertone: colours the feeling without taking over
            out[n] = c, w[n++] = 0.25f * dt;
        }
    }
    return n;
}

// ------------------------------------------------------------------------------------------------------- birth
void Mind::birth(uint64_t seed, bool rareQuiet) {
    *this = Mind{};
    rng = Rng(seed ^ 0x9e3779b97f4a7c15ull);
    quiet = rareQuiet;
    // Most are greedy, touchy, loud and out for themselves.
    static const float MEAN[TRAIT_COUNT] = {
        .82f, .84f, .66f, .64f, .58f, .62f, .60f, .60f, .76f, .66f,   // GREED SELFISH TEMPER IMPULSE COWARD PAINFUL SHAMEFUL VAIN CLEAN PRIDE
        .56f, .62f, .60f, .55f, .20f, .22f, .28f, .50f, .34f, .16f,   // TEARFUL LOUD DRAMA DECEIT POLITE DUTIFUL PATIENT CURIOUS SOCIAL EMPATHY
        .64f, .60f, .50f, .50f, .28f, .60f, .50f, .62f, .52f, .42f,   // JEALOUS GRUDGE RESILIENT OPTIMIST TRUSTING STUBBORN LAZY VIGOUR DOMINANT HUMOUR
        .52f, .50f, .55f, .55f, .50f, .40f, .40f, .56f, .30f, .54f,   // JUMPY FOCUS MEMORY LEARNING TOUCHY CLAUSTRO OBSESSIVE TALKATIVE SUPERSTITIOUS BRAVADO
        .16f, .42f, .24f, .42f};                                      // CRUEL CLEVER AGILE LOYAL
    for (size_t i = 0; i < TRAIT_COUNT; i++) trait[i] = clampf(rng.trait(MEAN[i], 0.17f), 0.02f, 0.98f);
    // Cruelty has no ceiling: most have little of it, one in twelve enjoys it, one in fifty lives for it.
    if (const float k = rng.f(); k < 0.02f) trait[CRUEL] = rng.range(0.94f, 1.f), trait[EMPATHY] = rng.range(0, 0.04f), trait[DOMINANT] = std::max(trait[DOMINANT], 0.7f);
    else if (k < 0.10f) trait[CRUEL] = rng.range(0.68f, 0.94f), trait[EMPATHY] *= 0.35f;
    if (rng.chance(0.14f)) trait[AGILE] = rng.range(0.72f, 1.f);          // knows from the first day how one gets into a carton
    if (rng.chance(0.13f)) trait[CLEVER] = rng.range(0.74f, 1.f), trait[PATIENT] = std::max(trait[PATIENT], 0.5f);
    trait[LOYAL] = sat(trait[LOYAL] + 0.25f * (trait[EMPATHY] - 0.16f) + 0.15f * (trait[SOCIAL] - 0.34f));
    if (quiet) {
        trait[POLITE] = rng.range(0.80f, 0.98f), trait[LOUD] = rng.range(0.05f, 0.25f), trait[DUTIFUL] = rng.range(0.60f, 0.95f);
        trait[PATIENT] = rng.range(0.65f, 0.95f), trait[BRAVADO] = rng.range(0.02f, 0.2f), trait[TALKATIVE] = rng.range(0.05f, 0.3f);
        trait[TEMPER] = rng.range(0.55f, 0.9f), trait[GRUDGE] = rng.range(0.7f, 0.98f);   // underneath, nothing is forgiven
    }
    for (auto& q : quirk) q = rng.chance(0.22f) ? rng.range(0.4f, 1) : 0;
    phys[BLOOD] = 1, phys[PRESSURE] = 0.55f, phys[HEART] = 0.35f, phys[BREATH] = 0.3f, phys[IMMUNITY] = rng.trait(0.7f, 0.12f), phys[WARMTH] = 0.5f;
    phys[AWAKE] = 1, phys[CLOTTING] = rng.trait(0.55f, 0.14f), phys[SKIN] = 1;
    belief[B_SHIP] = 0.45f + 0.35f * trait[OPTIMIST] + 0.15f * trait[PRIDE], belief[B_PIT] = 0.35f * (1 - trait[OPTIMIST]) + 0.1f;
    belief[B_HAND_KIND] = 0.25f + 0.25f * trait[TRUSTING], belief[B_HAND_CRUEL] = 0.04f + 0.10f * trait[COWARD], belief[B_FAIR] = 0.4f * trait[TRUSTING] + 0.1f;
    belief[B_RIVALS] = 0.4f + 0.5f * trait[JEALOUS], belief[B_WORTH] = 0.4f + 0.5f * trait[PRIDE], belief[B_INTACT] = 1, belief[B_CLEAN_PLACE] = 0.8f;
    belief[B_CLEANING_SHIPS] = 0.2f * trait[DUTIFUL] + 0.15f * trait[CLEAN];
    // Born knowing what everyone knows: hands hurt, scissors end you, the box is the way out.
    assoc[C_HAND][O_PAIN] = 0.04f + 0.08f * trait[COWARD], assoc[C_SCISSORS][O_PAIN] = 0.95f, assoc[C_KNIFE][O_PAIN] = 0.9f, assoc[C_PRESS][O_PAIN] = 0.9f;
    assoc[C_CHUTE][O_PIT] = 0.85f, assoc[C_BOX][O_SHIP] = 0.75f, assoc[C_GATE][O_SHIP] = 0.6f, assoc[C_TWO_FINGERS][O_PAIN] = 0.45f, assoc[C_SLEEVE][O_SHAME] = 0.5f;
    assoc[C_LIFTED][O_PAIN] = 0.08f, assoc[C_CLOTH][O_CARE] = 0.25f, assoc[C_CRUMB][O_CARE] = 0.4f, assoc[C_STROKE][O_CARE] = 0.2f;
    for (auto& n : need) n = rng.range(0.1f, 0.3f);
    need[N_SHIPPING] = 0.6f + 0.35f * trait[GREED];
    need[N_PRIVACY] = 0.35f + 0.3f * trait[TOUCHY];
    assoc[C_GUN][O_PAIN] = 0.25f + 0.25f * trait[COWARD];
    weeper = rng.chance(0.03f);
    for (float& b : bent) b = rng.f();
}

// ----------------------------------------------------------------------------------------------------- pain
int Ordeal::tier() const {
    static const int T[] = {0, 1, 2, 3, 3, 3, 3, 4, 5, 5};
    return T[size_t(kind)];
}
static Ache acheOf(Stim s, float force) {
    switch (s) {
        case S_IMPACT: return force < 0.34f ? Ache::Bump : force < 0.72f ? Ache::Blow : Ache::Crash;
        case S_FALL: case S_POKE: case S_FLY_PECK: return Ache::Bump;
        case S_PUNCHED: return Ache::Blow;
        case S_SHOT: return Ache::Sting;
        case S_RUBBED: return Ache::Scrape;
        case S_SQUEEZE: case S_STRETCH: return Ache::Stretch;
        case S_KNIFE_CUT: case S_STABBED: case S_PINNED: return Ache::Stab;
        case S_PRESSED: return Ache::Crush;
        case S_TEAR: case S_CUT: case S_EYE_LOST: case S_BURN: return Ache::Maim;
        default: return Ache::None;
    }
}
Mind::Nerve Mind::nerve() const {
    const float De = emo[DESPAIR], hot = std::max(emo[RAGE], 0.7f * emo[ANGER]), P = emo[PANIC];
    float w[5];
    w[0] = 0.02f + 0.45f * trait[IMPULSE] + 0.35f * trait[VIGOUR] + 0.25f * trait[STUBBORN] + 0.30f * P - 0.6f * De + 1.1f * bent[0];
    w[1] = 0.22f + 0.60f * trait[JUMPY] + 0.35f * trait[COWARD] - 0.3f * trait[IMPULSE] - 0.3f * De + 1.1f * bent[1] - 0.35f * hot;
    w[2] = 0.26f + 0.80f * De + 0.45f * trait[LAZY] - 0.45f * trait[RESILIENT] - 0.7f * hot + 1.1f * bent[2];
    w[3] = 0.28f + 0.80f * trait[EMPATHY] + 0.45f * social + 0.25f * common() + 0.25f * trait[DOMINANT] - 0.40f * trait[COWARD] - 0.40f * De - 0.20f * P + 1.1f * bent[3];
    w[4] = -0.06f + 0.55f * trait[SELFISH] + 0.45f * trait[DECEIT] - 0.6f * trait[EMPATHY] - 0.4f * De + 1.1f * bent[4];
    size_t b = 0;
    for (size_t i = 1; i < 5; i++) if (w[i] > w[b]) b = i;
    return Nerve(b);
}
void Mind::lift(float x) { emo[DESPAIR] = std::max(0.f, emo[DESPAIR] - x), mood[DESPAIR] = std::max(0.f, mood[DESPAIR] - 1.2f * x); }
float Mind::dread() const {
    const float t = std::max(trust, 0.f);
    return sat((belief[B_HAND_CRUEL] + 0.35f * std::max(expects(C_HAND, O_PAIN) - 0.25f, 0.f) - 0.28f) / 0.50f) * (1 - smooth(0.05f, 0.50f, t)) + 0.5f * std::max(-trust - 0.25f, 0.f);
}
Tie Mind::footing() const {
    static const float NEED[TIES] = {-2, 0.02f, 0.12f, 0.28f, 0.45f, 0.55f, 0.62f};
    int k = int(hand.tie);
    while (k > 0 && trust < NEED[k]) k--;
    return Tie(k);
}
float Mind::common() const { return smooth(0.42f, 0.90f, belief[B_HAND_CRUEL]) * sat(0.35f + 0.5f * trait[EMPATHY] + 0.8f * social + 0.25f * trait[GRUDGE] - 0.3f * emo[CONTEMPT]); }
float Mind::scum() const {
    float s = 0.30f * trait[SELFISH] + 0.28f * trait[DECEIT] + 0.24f * trait[BRAVADO] + 0.22f * trait[DOMINANT] + 0.18f * trait[HUMOUR] + 0.12f * trait[GREED] - 0.45f * trait[EMPATHY] - 0.35f * trait[POLITE];
    if (quiet && !snapped) s = 0;
    return sat(1.5f * s - 0.12f + 0.45f * high);
}
void Mind::persona(float w[5]) const {
    auto sharp = [](float x) { return x * x * x * 2.2f; };
    w[0] = 0.55f;
    w[1] = sharp(0.40f * trait[DECEIT] + 0.35f * trait[HUMOUR] + 0.35f * trait[GREED]);
    w[2] = sharp(0.50f * trait[COWARD] + 0.55f * trait[TEARFUL]);
    w[3] = sharp(0.45f * trait[TEMPER] + 0.35f * trait[BRAVADO] + 0.30f * trait[DOMINANT]);
    w[4] = sharp(1.3f * std::max(trait[POLITE] - 0.25f, 0.f));
    if (quiet && !snapped) w[1] *= 0.05f, w[3] *= 0.03f, w[4] = 3;
    else if (quiet) w[4] = 0, w[3] = 2.5f;                     // the good manners are gone for good
    if (emo[FEAR] + emo[PANIC] > 0.7f) w[2] *= 1.8f, w[3] *= 0.5f + 0.5f * trait[BRAVADO];
}

// The way it is by nature, which its voice goes with all its life: 0 cheeky, 1 timid, 2 rough, 3 gentle.
int Mind::manner() const {
    if (quiet) return 3;
    const float w[4] = {0.40f * trait[DECEIT] + 0.35f * trait[HUMOUR] + 0.35f * trait[GREED], 0.50f * trait[COWARD] + 0.55f * trait[TEARFUL],
                        0.45f * trait[TEMPER] + 0.35f * trait[BRAVADO] + 0.30f * trait[DOMINANT], 1.3f * std::max(trait[POLITE] - 0.25f, 0.f)};
    return int(std::max_element(w, w + 4) - w);
}

Relation& Mind::relation(int id) {
    for (auto& r : relations)
        if (r.id == id) return r;
    if (relations.size() >= 40) {      // forget the least familiar, never a friend
        size_t lo = 0;
        for (size_t i = 1; i < relations.size(); i++)
            if (relations[i].known + 3 * relations[i].bond + float(relations[i].trust.tie) < relations[lo].known + 3 * relations[lo].bond + float(relations[lo].trust.tie)) lo = i;
        relations[lo] = Relation{};
        relations[lo].id = id;
        return relations[lo];
    }
    relations.push_back({});
    relations.back().id = id;
    relations.back().like = -0.12f * trait[JEALOUS] + 0.1f * trait[SOCIAL];
    return relations.back();
}
const Relation* Mind::knows(int id) const {
    for (const auto& r : relations)
        if (r.id == id) return &r;
    return nullptr;
}

// ----------------------------------------------------------------------------------------------------- learning
void Mind::learn(int outcome, float amount) {
    if (outcome < 0) return;
    float total = 0;
    for (size_t c = 0; c < CUE_COUNT; c++) total += assoc[c][size_t(outcome)] * cueTrace[c];
    float err = amount - total;       // Rescorla-Wagner: only the surprise teaches
    for (size_t c = 0; c < CUE_COUNT; c++) {
        float a = (0.10f + 0.30f * trait[LEARNING]) * cueTrace[c] * (err < 0 ? 0.35f : 1.f);
        assoc[c][size_t(outcome)] = clampf(assoc[c][size_t(outcome)] + a * err, -0.3f, 1.f);
    }
}

void Mind::remember(const Event& e, float valence, float weight) {
    if (weight < 0.07f) return;
    if (e.type != S_NOTHING && e.type != S_ALONE && e.type != S_DARK) {      // for life
        const bool saw = (e.type >= S_SEE_THROWN && e.type <= S_SEE_CLEANING) || e.type == S_SEE_CORPSE || e.type == S_SEE_FIGHT || e.type == S_SEE_BLOOD || e.type == S_FRIEND_DEAD || e.type == S_FRIEND_DYING || e.type == S_SEE_PROMISE;
        Trace t;
        t.at = ctx_.now, t.who = saw ? -1 : e.source, t.whom = saw ? e.source : self, t.what = e.type, t.valence = int8_t(clampf(valence, -1, 1) * 100), t.weight = uint8_t(sat(weight) * 255), t.place = ctx_.spot, t.src = saw ? Trace::Saw : Trace::Own;
        annals.note(t, appraisal(e.type).cue);
    }
    if (weight < 0.25f) return;
    // Weak memories are overwritten first when the ring is full.
    size_t at = size_t(memoryAt) % memory.size();
    if (memory[at].weight > 180 && weight < 0.7f) memoryAt++, at = size_t(memoryAt) % memory.size();
    memory[at] = {e.type, int8_t(clampf(valence, -1, 1) * 100), uint8_t(sat(weight) * 255), int16_t(e.source), ctx_.day};
    memoryAt++;
}

// ------------------------------------------------------------------------------------------------------- feeling
void Mind::feel(const Event& in) {
    if (in.type == S_NONE || in.type >= STIM_COUNT || !(in.strength > 0)) return;
    Event e = in;
    e.strength = std::min(e.strength, 1.f);
    if (phys[AWAKE] < 0.05f && appraisal(e.type).rank < 2) return;
    // what fills it, and what takes a load off its mind
    switch (e.type) {
        case S_ATE_WHITE: eat(5 * e.strength); break;
        case S_ATE_BLACK: eat(4 * e.strength); break;
        case S_ATE_JUNK: eat(6 * e.strength); break;
        case S_ATE_MIKAN: eat(8 * e.strength); break;
        case S_FLY_EATEN: eat(2); break;
        case S_STROKE: case S_HUSHED: case S_TALKED: case S_NURSED: ease(0.35f * e.strength); break;
        case S_PLAYED: case S_COMFORTED: case S_CONSOLED: case S_HUGGED: case S_NEST: ease(0.8f * e.strength); break;
        case S_CLEANED_PLACE: case S_WIPED: case S_SLEEVE_ON: ease(0.8f * e.strength); break;
        case S_ESCAPED: case S_HOME: case S_FAMILY: case S_RESCUED: ease(3 * e.strength); break;
        default: break;
    }
    const Appraisal& a = appraisal(e.type);
    // How much this kind of thing concerns this one.
    float rel = 1 + habit[e.type];
    rel += 0.5f * (trait[COWARD] - 0.5f) * a.threat + 0.6f * (trait[SHAMEFUL] - 0.5f) * a.shame + 0.6f * (trait[CLEAN] - 0.5f) * std::max(a.disgust, 0.f) + 0.4f * trait[GREED] * std::max(a.ship, 0.f);
    if (a.cue >= 0) rel += 0.5f * std::max(assoc[size_t(a.cue)][O_PAIN], assoc[size_t(a.cue)][O_PIT]);
    if (a.cue >= 0 && a.threat + a.hurt > 0.15f) rel += 0.9f * annals.scar[size_t(a.cue)];      // once burned
    rel *= 0.45f + 0.55f * phys[AWAKE];
    traffic.push(e, std::max(rel, 0.1f));
    if (a.cue >= 0) cueTrace[size_t(a.cue)] = std::max(cueTrace[size_t(a.cue)], e.strength);
    // Tissue does not wait for attention.
    if (a.hurt > 0) {
        float p = a.hurt * e.strength * (0.55f + 0.9f * trait[PAINFUL]) * (1 - 0.55f * phys[ENDORPHIN]) * (1 - 0.6f * phys[SHOCK]);
        // A wound that throbs by itself is the pain that is there already: it tells of it and adds nothing, or no pain would ever end.
        if (e.type == S_WOUND_THROB && e.source < 0) pain[e.part] = std::max(pain[e.part], std::min(p, 0.3f)), p *= 0.5f;
        else pain[e.part] = sat(pain[e.part] + p * (1 - 0.5f * pain[e.part]));
        phys[ADRENALINE] = sat(phys[ADRENALINE] + 0.5f * p);
        // A new ordeal begins, unless a worse one is still going on.
        const Ache k = acheOf(e.type, e.strength);
        if (k != Ache::None && a.hurt * e.strength > 0.015f) {
            Ordeal o;
            o.kind = k, o.part = e.part, o.force = e.strength;
            static const float SPAN[] = {0, 1.1f, 2.6f, 5.6f, 3.4f, 3.2f, 1.6f, 11, 22, 25};
            o.span = SPAN[size_t(k)] * (0.65f + 0.7f * trait[PAINFUL]) * (0.6f + 0.5f * e.strength) * (1 - 0.35f * high);
            float was = float(ordeal.tier()) * ordeal.left();
            const float again = k == ordeal.kind && ordeal.t < 3 ? 0.35f : 1.f;       // the same wound, still
            if (float(o.tier()) + 0.15f >= was) ordeal = o;
            else ordeal.force = std::min(1.f, ordeal.force + 0.15f * e.strength), ordeal.t = std::max(0.f, ordeal.t - 0.4f);
            static const float WEAR[] = {0, .01f, .04f, .16f, .07f, .05f, .02f, .24f, .60f, .62f};
            torment = std::min(torment + again * WEAR[size_t(k)] * (0.5f + 0.8f * trait[PAINFUL]) * (0.4f + 0.6f * e.strength), 2.6f);      // past that there is no more to be felt
        }
    }
}

void Mind::appraise(const Traffic::Episode& ep, float w) {
    const Event& e = ep.ev;
    const Appraisal& a = appraisal(e.type);
    float s = e.strength * w;
    float cuePain = a.cue >= 0 ? std::max(assoc[size_t(a.cue)][O_PAIN], 0.f) : 0, cueShip = a.cue >= 0 ? std::max(assoc[size_t(a.cue)][O_SHIP], 0.f) : 0;
    float cuePit = a.cue >= 0 ? std::max(assoc[size_t(a.cue)][O_PIT], 0.f) : 0, cueCare = a.cue >= 0 ? std::max(assoc[size_t(a.cue)][O_CARE], 0.f) : 0, cueShame = a.cue >= 0 ? std::max(assoc[size_t(a.cue)][O_SHAME], 0.f) : 0;

    float control = 0.25f * trait[DOMINANT] + 0.2f * trait[RESILIENT] + 0.15f * belief[B_WORTH];
    float despair = emo[DESPAIR];
    float threat = a.threat * (0.70f + 0.75f * trait[COWARD]) * (1 + 0.7f * (a.cue >= 0 ? annals.scar[size_t(a.cue)] : 0.f)) * (1.25f - control) + a.threat * 0.8f * (cuePain + 0.6f * cuePit);
    // A hand means whatever this one has learned that hands mean.
    if (a.cue == C_HAND || a.cue == C_LIFTED) {
        // what really hurts or tosses it about frightens anybody; the mere hand only those who have reason to be afraid of it
        const float real = a.hurt > 0 || e.type == S_THROWN || e.type == S_SHAKE || e.type == S_STRETCH ? 0.75f * (1 - 0.6f * std::max(trust, 0.f)) : 0.f;
        threat *= std::max(real, 1.35f * dread() * std::max(0.2f, 1 - 0.35f * cueCare)) * (1.50f - 1.10f * grip);      // and the flesh remembers as well
    }
    if (e.type == S_SQUEEZE || e.type == S_THROWN || e.type == S_TEAR || e.type == S_CUT || e.type == S_SHAKE || e.type == S_RUBBED || e.type == S_PINNED || e.type == S_KNIFE_CUT) grip = std::max(0.f, grip - 0.11f * s);
    if (e.type == S_STROKE || e.type == S_HUSHED || e.type == S_WIPED) grip += 0.05f * s * (1 - grip);
    if (ctx_.place == AT_PIT || ctx_.place == AT_PRESS) threat *= 1.1f;
    threat = std::max(threat, 0.f);
    float hurt = a.hurt * (0.6f + 0.8f * trait[PAINFUL]);
    float used = std::min(nakedDays / 20.f, 1.f);         // grows used to it
    float shame = a.shame * (0.45f + 1.1f * trait[SHAMEFUL]) * (1 - 0.75f * used) * (1 - 0.6f * trait[BRAVADO] * (e.type == S_NAKED || e.type == S_SEE_NAKED ? 1.f : 0.3f)) + 0.3f * a.shame * cueShame;
    float disgust = a.disgust * (0.4f + 1.1f * trait[CLEAN]);
    float loss = std::max(a.loss, 0.f), insult = std::max(a.insult, 0.f);
    float fight = trait[TEMPER] * (0.6f + 0.6f * trait[IMPULSE]) * (1.15f - 0.75f * threat * trait[COWARD]);
    float anger = (insult * 0.95f + loss * 0.45f + hurt * 0.35f + std::max(disgust, 0.f) * 0.18f) * std::max(fight, 0.05f);
    // The rare one that does not want to go: the carton is a grave to it, a pocket the way out.
    const float going = contrary ? (a.ship > 0 ? -0.85f : 0.25f) * a.ship : a.ship;
    if (contrary && a.ship > 0.4f) threat = std::max(threat, 0.7f * a.ship);
    float ship = going * (0.55f + 0.6f * trait[GREED]) + std::max(going, 0.f) * 0.3f * cueShip;
    float gain = a.gain * (0.6f + 0.5f * trait[GREED]);
    if (contrary && e.type == S_POCKETED) gain = 0.9f, threat = 0;

    // Others' luck and misery: they barely care, unless they have learned to.
    float bond = 0;
    if (e.source >= 0) {
        Relation& r = relation(e.source);
        r.known = sat(r.known + 0.05f * w);
        bond = r.like;
        if (e.type == S_PUNCHED || e.type == S_PUSHED || e.type == S_MOCKED || e.type == S_ROBBED || e.type == S_STABBED || e.type == S_ROOM_LOST)
            r.like = clampf(r.like - 0.30f * s * (0.5f + trait[GRUDGE]), -1, 1), r.fear = sat(r.fear + 0.2f * s * trait[COWARD]), anger *= 1.25f;
        if (e.type == S_ARMED || e.type == S_STABBED) r.fear = sat(r.fear + 0.35f * s * (0.4f + trait[COWARD]));
        if (e.type == S_TALKED || e.type == S_PLAYED || e.type == S_PAID) r.like = clampf(r.like + 0.05f * s * (0.5f + trait[SOCIAL] + social), -1, 1);
        // Whoever brought it about is remembered: the one who shoved it into the wall, down the shaft, under the press.
        if (e.type == S_IMPACT || e.type == S_FALL || e.type == S_TOPPLED || e.type == S_PRESSED || e.type == S_CHUTE_DROP || e.type == S_TRAPPED) {
            float wrong = s * (0.18f + 0.55f * a.hurt + 0.75f * std::max(a.threat - 0.6f, 0.f));
            r.like = clampf(r.like - wrong * (0.6f + trait[GRUDGE]), -1, 1), r.fear = sat(r.fear + 0.5f * wrong * trait[COWARD]);
            anger += 0.8f * wrong * trait[TEMPER];
        }
        if (e.type == S_NURSED) r.like = clampf(r.like + 0.28f * s, -1, 1), r.respect = sat(r.respect + 0.15f * s);
        if (e.type == S_ACCUSED || e.type == S_BETRAYED || e.type == S_JUDGED) r.like = clampf(r.like - (e.type == S_JUDGED ? 0.2f : 0.55f) * s * (0.5f + trait[GRUDGE]), -1, 1);
        if (e.type == S_FORGIVEN || e.type == S_WARNED) r.like = clampf(r.like + 0.20f * s, -1, 1);
        // cruelty from one's own kind is never forgotten, and neither is the opposite
        if (e.type == S_HUMILIATED || e.type == S_BURGLED || e.type == S_EYE_LOST)
            r.like = clampf(r.like - (e.type == S_BURGLED ? 0.45f : 0.95f) * s * (0.5f + trait[GRUDGE]), -1, 1), r.fear = sat(r.fear + (e.type == S_BURGLED ? 0.f : 0.5f) * s * (0.4f + trait[COWARD])), r.bond *= 1 - 0.7f * s;
        if (e.type == S_PUNCHED || e.type == S_STABBED || e.type == S_ROBBED || e.type == S_BETRAYED || e.type == S_TRAPPED) r.bond = std::max(0.f, r.bond - 0.14f * s);
        // trust is a ledger of its own: liking somebody is not relying on him
        Trust& t = r.trust;
        const float bad = e.type == S_BETRAYED ? 160.f : e.type == S_STABBED || e.type == S_SHOT || e.type == S_EYE_LOST || e.type == S_HUMILIATED ? 260.f : e.type == S_ROBBED || e.type == S_BURGLED || e.type == S_TRAPPED || e.type == S_GIFT_TAKEN ? 90.f
                        : e.type == S_PUNCHED || e.type == S_SLEEVE_OFF || e.type == S_ACCUSED ? 26.f : e.type == S_MOCKED || e.type == S_PUSHED ? 4.f : 0.f;
        if (bad > 0) t.lose(bad * s * (0.7f + 0.6f * trait[GRUDGE]));
        const float good = e.type == S_RESCUED ? 60.f : e.type == S_DRESSED_WOUND ? 30.f : e.type == S_NURSED ? 14.f : e.type == S_CONSOLED ? 14.f : e.type == S_HUGGED ? 8.f : e.type == S_HELPED || e.type == S_COMFORTED ? 7.f : e.type == S_GANG ? 6.f
                         : e.type == S_PAID || e.type == S_WARNED ? 5.f : e.type == S_PLAYED || e.type == S_FORGIVEN ? 3.f : e.type == S_TALKED ? 1.2f : 0.f;
        if (good > 0) t.gain(good * s * (0.6f + 0.8f * trait[TRUSTING]) * (r.like < -0.3f ? 0.3f : 1.f));
        if (e.type == S_RESCUED) t.prove(Trust::Saved, 25);
        if (e.type == S_DRESSED_WOUND || e.type == S_NURSED) t.prove(Trust::Nursed, 15);
        if (e.type == S_CONSOLED) t.prove(Trust::Consoled, 12);
        const float warm = e.type == S_RESCUED ? 0.22f : e.type == S_DRESSED_WOUND ? 0.14f : e.type == S_HUGGED ? 0.07f : e.type == S_CONSOLED ? 0.08f : e.type == S_NURSED || e.type == S_HELPED ? 0.035f
                         : e.type == S_COMFORTED || e.type == S_GANG ? 0.03f : e.type == S_PLAYED ? 0.012f : e.type == S_TALKED ? 0.008f : 0.f;
        if (warm > 0 && r.like > -0.2f) {
            r.bond = sat(r.bond + warm * s * (0.45f + 0.9f * trait[LOYAL] + 0.3f * social) * (1.05f - r.bond));
            if (warm > 0.05f) r.like = clampf(r.like + 1.6f * warm * s, -1, 1), r.respect = sat(r.respect + warm * s);
        }
        bond = std::max(bond, r.bond);
        if (e.type == S_HELPED || e.type == S_COMFORTED || e.type == S_GANG) r.like = clampf(r.like + 0.22f * s * (0.5f + trait[SOCIAL] + social), -1, 1), r.respect = sat(r.respect + 0.1f * s);
    }
    float care = trait[EMPATHY] * 0.6f + social * 0.5f + 0.4f * std::max(bond, 0.f);
    bool witness = e.type >= S_SEE_THROWN && e.type <= S_SEE_DEATH;
    if (witness) {
        add(CONTEMPT, s * 0.30f * trait[SELFISH] * (1 - care) * (1 - threat));       // better him than me
        add(GRIEF, s * 0.7f * care * std::max(bond + 0.2f, 0.f));
        if (e.type == S_SEE_THROWN || e.type == S_SEE_TORN) add(RELIEF, s * 0.15f * trait[SELFISH]);
    }
    if (e.type == S_SEE_CHOSEN || e.type == S_SEE_FED) add(ENVY, s * (0.35f + 0.6f * trait[JEALOUS]) * (1 - std::max(bond, 0.f)));

    float dull = 1 - 0.70f * despair;       // the given-up feel most things less
    add(FEAR, s * threat * 0.75f * dull);
    if (threat > 0.75f) add(PANIC, s * (threat - 0.6f) * (0.6f + 0.8f * trait[COWARD]) * dull);
    add(DISTRESS, s * hurt * 0.9f);
    vexed(s * anger * dull > 0.02f ? e.source : -1, s * anger * dull);
    if (anger > 0.45f || (emo[ANGER] > 0.7f && anger > 0.2f)) add(RAGE, s * (anger * 0.55f + 0.2f * trait[IMPULSE] * insult) * dull);
    add(SHAME, s * shame * dull);
    if (disgust > 0) add(DISGUST, s * disgust * 0.8f * (1 - 0.5f * mood[DISGUST]));
    else emo[DISGUST] = sat(emo[DISGUST] + s * disgust);
    add(SADNESS, s * (loss * 0.45f + std::max(-ship, 0.f) * 0.45f) * (0.6f + 0.6f * trait[TEARFUL]));
    if (loss > 0.7f) add(GRIEF, s * loss * 0.5f);
    if (ship > 0) add(HOPE, s * ship * 0.8f), add(JOY, s * ship * 0.55f), add(SWAGGER, s * ship * 0.4f * trait[PRIDE]);
    add(JOY, s * gain * 0.55f);
    if (gain > 0 && emo[FEAR] > 0.3f) add(RELIEF, s * gain * 0.6f);
    if (a.novelty > 0) add(INTEREST, s * a.novelty * 0.4f * trait[CURIOUS] * (1 - threat)), emo[BOREDOM] *= 1 - 0.7f * s * a.novelty;
    else add(BOREDOM, -s * a.novelty * 0.25f * (1.1f - trait[PATIENT]));
    if (a.social > 0) emo[LONELY] *= 1 - 0.6f * s * a.social;
    // a good word, a hand, a little luck: whoever had given up finds back, a step at a time
    if (const float up = e.type == S_TALKED ? 0.025f : e.type == S_COMFORTED || e.type == S_HELPED || e.type == S_PLAYED || e.type == S_NURSED ? 0.050f : e.type == S_CONSOLED || e.type == S_HUGGED || e.type == S_GIFT ? 0.070f : e.type == S_STROKE || e.type == S_HUSHED ? 0.030f : e.type == S_RESCUED ? 0.150f : 0.f; up > 0) lift(up * s * (0.7f + 0.6f * social));
    else add(LONELY, -s * a.social * 0.3f * (0.3f + trait[SOCIAL] + social));
    if (e.type == S_CRUMB_SEEN || e.type == S_SEE_FED) add(CRAVING, s * (0.4f + 0.6f * trait[GREED]) * (1.2f - belief[B_FED]));
    if (e.type == S_SEE_CORPSE) {                    // whoever has lived among the dead for long looks past them
        add(DESPAIR, s * 0.10f * (1.1f - trait[RESILIENT]));
        if (bond > 0.2f) add(GRIEF, s * 0.8f * bond);
    }
    if (e.type == S_FRIEND_DEAD) add(GRIEF, 0.35f + 0.65f * s), add(SADNESS, 0.6f * s), add(DESPAIR, s * 0.30f * (1.15f - trait[RESILIENT]) * (0.5f + trait[LOYAL])), add(LONELY, 0.7f * s), emo[JOY] *= 1 - s, emo[SWAGGER] *= 1 - s;
    if (e.type == S_FRIEND_DYING) add(GRIEF, 0.3f * s), add(PANIC, 0.25f * s * trait[LOYAL]);
    if (e.type == S_CONSOLED || e.type == S_HUGGED) emo[GRIEF] *= 1 - 0.12f * s, emo[LONELY] *= 1 - 0.5f * s, emo[DESPAIR] *= 1 - 0.06f * s, emo[FEAR] *= 1 - 0.25f * s;
    if (e.type == S_CALMED) emo[RAGE] *= 1 - 0.75f * s, emo[ANGER] *= 1 - 0.55f * s, phys[ADRENALINE] *= 1 - 0.4f * s;
    if (e.type == S_HUMILIATED) shamed = std::min(shamed + (3 + 7 * trait[SHAMEFUL]) * s, 40.f), add(DESPAIR, 0.10f * s * (1.1f - trait[RESILIENT]));
    if (e.type == S_SLEEVE_OFF && e.source < 0) shamed = std::min(shamed + 1.6f * s * trait[SHAMEFUL], 40.f);
    // What the inspector does is added up. One with a bad past needs far more of it than one that was always treated well.
    {
        const float past = (0.30f + 0.70f * sat(0.5f + 0.5f * trust)) * (1 - 0.55f * belief[B_HAND_CRUEL]) * (0.6f + 0.8f * trait[TRUSTING]);
        const float up = e.source != -1 ? 0.f : e.type == S_STROKE ? 0.010f : e.type == S_HUSHED ? 0.012f : e.type == S_WIPED ? 0.010f : e.type == S_COVERED ? 0.008f : e.type == S_GIFT ? 0.10f : 0.f;
        const float dn = e.source != -1 ? 0.f : e.type == S_THROWN ? 0.05f : e.type == S_TEAR || e.type == S_CUT || e.type == S_KNIFE_CUT ? 0.22f : e.type == S_SHOT ? 0.10f : e.type == S_PINNED ? 0.18f : e.type == S_PROMISE ? 0.25f
                         : e.type == S_GIFT_TAKEN ? 0.45f : e.type == S_SLEEVE_OFF ? 0.06f : e.type == S_SQUEEZE || e.type == S_SHAKE ? 0.03f : e.type == S_SWEEP || e.type == S_PRESS_NEAR ? 0.10f : 0.f;
        // a friend is forgiven a good deal; and what family does hurts, but does not undo all the years
        static const float LENIENT[TIES] = {1, 1, 0.9f, 0.75f, 0.55f, 0.40f, 0.25f};
        trust = clampf(trust + up * s * past * (1 - std::max(trust, 0.f)) - dn * s * (0.7f + 0.5f * trait[GRUDGE]) * LENIENT[int(hand.tie)], -1, 1);
        if (up > 0 || dn > 0) handWhy = uint8_t(e.type);
    }
    if (e.type == S_NURSED) emo[FEAR] *= 1 - 0.25f * s, emo[DISTRESS] *= 1 - 0.35f * s, torment *= 1 - 0.3f * s;
    if (e.type == S_WON_FIGHT || e.type == S_FLY_KILLED) add(SWAGGER, s * (0.3f + 0.5f * trait[PRIDE]));

    // Hope lost for good: the pit, a rejection at the gate, the press.
    float crush = std::max(-ship, 0.f) * (0.35f + 0.5f * (1 - trait[OPTIMIST])) + loss * 0.12f + threat * std::max(threat - 0.9f, 0.f) * 0.3f;
    add(DESPAIR, s * crush * 0.45f * (1.15f - trait[RESILIENT]) * (1 - emo[RAGE] * 0.6f));
    if (ship > 0) emo[DESPAIR] = std::max(0.f, emo[DESPAIR] - s * ship * 0.6f);
    if (gain > 0.3f) emo[DESPAIR] = std::max(0.f, emo[DESPAIR] - s * gain * 0.12f);

    phys[ADRENALINE] = sat(phys[ADRENALINE] + s * (0.5f * threat + 0.35f * anger + 0.25f * std::max(a.arousal, 0.f)));
    phys[CORTISOL] = sat(phys[CORTISOL] + s * 0.06f * (threat + shame + loss));

    // ---- beliefs move toward what just happened
    auto to = [&](Belief b, float v, float k) { belief[b] = lerp(belief[b], v, sat(k * s)); };
    switch (e.type) {
        case S_PASSED: to(B_SHIP, 0.9f, 0.4f), to(B_FAIR, 1, 0.2f), to(B_PIT, 0.1f, 0.3f); break;
        case S_BOXED: case S_SEALED: to(B_SHIP, 1, 0.8f), to(B_PIT, 0, 0.7f); break;
        case S_NOT_CHOSEN: to(B_SHIP, 0.1f, 0.6f), to(B_PIT, 0.9f, 0.6f), to(B_FAIR, 0, 0.4f); break;
        case S_CHUTE_NEAR: to(B_PIT, 0.95f, 0.35f); break;
        case S_CHUTE_DROP: case S_PIT_ARRIVE:
            to(B_PIT, 1, 1), to(B_SHIP, 0.05f + 0.15f * trait[OPTIMIST], 0.7f), to(B_FAIR, 0, 0.6f), to(B_WORTH, 0.2f, 0.4f);
            if (quiet && !snapped) {        // the gentle mask comes off, and everything swallowed comes with it
                snapped = true;
                add(RAGE, 0.35f + 0.6f * suppressed), add(ANGER, 0.7f), add(CONTEMPT, 0.6f);
                trait[LOUD] = 0.9f, trait[POLITE] = 0.05f, trait[BRAVADO] = 0.7f, trait[PATIENT] = 0.1f, trait[TALKATIVE] = 0.8f;
                emo[DESPAIR] *= 0.3f;
            }
            break;
        case S_LIFT_ACCEPT: to(B_SHIP, 0.95f, 0.9f), to(B_PIT, 0.2f, 0.7f), to(B_CLEANING_SHIPS, 1, 0.3f); break;
        case S_LIFT_REJECT: to(B_SHIP, 0.02f, 0.7f), to(B_WORTH, 0.1f, 0.4f); break;
        case S_STROKE: case S_WIPED: case S_ATE_WHITE: case S_SLEEVE_ON: to(B_HAND_KIND, 1, 0.12f), to(B_HAND_CRUEL, 0, 0.08f); break;
        case S_THROWN: case S_TEAR: case S_CUT: case S_KNIFE_CUT: case S_SQUEEZE: case S_RUBBED: case S_SHOT: case S_PINNED: if (e.source == -1) to(B_HAND_CRUEL, 1, 0.35f), to(B_HAND_KIND, 0, 0.3f); break;
        case S_PRESS_NEAR: to(B_RECYCLE, 1, 0.6f), to(B_DEATH, 0.9f, 0.5f); break;
        case S_SCISSORS_NEAR: to(B_CUT, 1, 0.6f), to(B_DEATH, 0.95f, 0.5f); break;
        case S_SCISSORS_SEEN: to(B_CUT, 0.6f, 0.3f); break;
        case S_SEE_CLEANING: case S_CLEANED_PLACE: to(B_CLEANING_SHIPS, 1, 0.10f * (0.4f + trait[DUTIFUL] + 0.5f * trait[CLEAN])), to(B_CLEAN_PLACE, 0.8f, 0.15f); break;
        case S_DIRT: case S_MOULD: to(B_CLEAN_PLACE, 0, 0.1f); break;
        case S_PART_LOST: to(B_INTACT, 0, 0.7f), to(B_WORTH, 0.3f, 0.2f), to(B_SHIP, 0.2f, 0.25f); break;
        case S_ATE_BLACK: to(B_FED, 0.8f, 0.3f); break;
        case S_ESCAPED: to(B_ESCAPE, 1, 0.8f); break;
        case S_POCKETED: to(B_SHIP, 0.2f, 0.4f); if (contrary) to(B_HAND_KIND, 1, 0.8f), to(B_HAND_CRUEL, 0, 0.5f); break;
        case S_PROMISE:                         // hoped for it, had it, lost it: nothing weighs more against a hand
            to(B_FAIR, 0, 0.9f), to(B_HAND_KIND, 0, 0.7f), to(B_HAND_CRUEL, 1, 0.45f), to(B_SHIP, 0.1f, 0.7f);
            trait[TRUSTING] = std::max(0.02f, trait[TRUSTING] - 0.16f * s), add(ANGER, 0.5f * s * (0.4f + trait[GRUDGE]));
            break;
        case S_SEE_PROMISE: to(B_FAIR, 0, 0.30f), to(B_HAND_KIND, 0, 0.30f), to(B_SHIP, 0.25f, 0.2f), trait[TRUSTING] = std::max(0.02f, trait[TRUSTING] - 0.04f * s); break;
        case S_GLOVE: to(B_HAND_CRUEL, 1, 0.12f), to(B_CUT, 0.8f, 0.2f); break;
        case S_HUSHED: to(B_HAND_KIND, 1, 0.14f), to(B_HAND_CRUEL, 0, 0.05f), emo[PANIC] *= 1 - 0.5f * s, emo[FEAR] *= 1 - 0.35f * s, emo[DISTRESS] *= 1 - 0.35f * s; break;
        case S_HOME: to(B_PIT, 0, 0.9f), to(B_SHIP, 0.1f, 0.8f); break;
        case S_MANAGER: to(B_WATCHED, 1, 0.6f); break;
        case S_SWEEP: to(B_DEATH, 1, 0.6f), to(B_HAND_CRUEL, 1, 0.2f); break;
        case S_SEE_CORPSE: to(B_DEATH, 0.7f, 0.15f); break;
        default: break;
    }
    if (e.type == S_ATE_WHITE) to(B_FED, 1, 0.4f);
    learn(a.outcome, w >= 0.5f ? (a.outcome == O_CARE ? std::max(gain, 0.4f) : a.outcome == O_PAIN ? std::max(a.hurt, 0.6f * a.threat) : 0.9f) * e.strength : 0.f);

    // Repetition: pain and terror sensitise, trifles wear off.
    float& h = habit[e.type];
    if (w > 0.5f) h = clampf(h + (a.hurt + a.threat > 0.8f ? 0.04f * trait[MEMORY] : -0.05f * (1 - 0.5f * trait[OBSESSIVE])), -0.7f, 0.8f);
    if (w > 0.35f) remember(e, gain + ship - threat - hurt - loss, (std::fabs(gain + ship) + threat + hurt + loss + shame) * 0.4f * e.strength);
    // Quiet ones swallow it.
    if (quiet && !snapped) suppressed = sat(suppressed + 0.10f * s * (anger + insult + shame));
}

// How firmly, how steadily: that is learned without a thought, and forgotten slowly.
void Mind::hold(float dt, float speed, float jerk) {
    const float rough = sat((jerk - 11) / 45) + 0.5f * sat((speed - 1.0f) / 1.6f);
    if (rough > 0.10f) grip = approach(grip, 0, 0.55f * rough * (0.6f + 0.6f * trait[MEMORY]), dt);
    else grip = approach(grip, 0.92f, 0.020f * (0.5f + trait[TRUSTING] + 0.5f * trait[LEARNING]), dt);
}

// ---------------------------------------------------------------------------------------------------------- tick
void Mind::tick(const Context& c) {
    // what the inspector has done for it, or to it, moves the same seven steps
    if (const float d = trust - handWas; std::fabs(d) > 1e-6f) {
        d > 0 ? hand.gain(d * 420) : hand.lose(-d * 500);
        handBy = handAgo < 1.5f && (handBy > 0) == (d > 0) ? handBy + d : d, handAgo = 0;
        if (d > 0.02f) hand.prove(Trust::Shared, 10);
        if (d > 0 && painTotal() > 0.25f) hand.prove(Trust::Nursed, 15);
        if (d > 0 && emo[FEAR] + emo[GRIEF] > 0.5f) hand.prove(Trust::Consoled, 12);
        handWas = trust;
    }
    ctx_ = c;
    float dt = clampf(c.dt, 0, 0.1f);
    clock += dt, handAgo += dt;
    if ((whyT_ -= dt) <= 0) {                                  // what every decision looks at
        whyT_ = 0.15f;
        if (!why.ready()) { uint64_t h = 1469598103934665603ull; for (float x : trait) h = (h ^ uint64_t(x * 65535)) * 1099511628211ull; why.born(h ^ uint64_t(self + 7) * 0x9E3779B97F4A7C15ull); }
        // its pace, its force, and how hard it finds to keep still: character about the middle of all there are, and the mood on top
        auto T = [&](Trait t, float middle) { return trait[t] - middle; };
        const float up = arousal() - 0.35f, low = std::max({emo[SADNESS], emo[GRIEF], emo[DESPAIR]}), hot = std::max(emo[ANGER], emo[RAGE]), tired = std::max(phys[FATIGUE], 0.8f * phys[SLEEPDEBT]), faint = sat(1 - phys[BLOOD]);
        Reason::Mood q;
        auto soft = [](float x) { return 1 / (1 + std::exp(-4.5f * x)); };      // the middle one on a middling day stands at one half, and nobody at the very end
        q.pace = soft(0.12f + 0.75f * T(IMPULSE, .64f) - 0.75f * T(PATIENT, .28f) + 0.35f * T(TEMPER, .66f) + 0.30f * T(VIGOUR, .62f) - 0.40f * T(LAZY, .50f) + 0.45f * up + 0.25f * hot + 0.30f * emo[PANIC] - 0.30f * low - 0.45f * tired - 0.25f * faint - 0.15f * phys[STIFFNESS]);
        q.force = soft(0.04f + 0.60f * T(VIGOUR, .62f) + 0.45f * T(DRAMA, .60f) + 0.40f * T(BRAVADO, .54f) + 0.30f * T(LOUD, .62f) - 0.35f * T(COWARD, .58f) + 0.35f * up + 0.35f * hot + 0.15f * emo[JOY] - 0.30f * emo[SHAME] - 0.25f * low - 0.45f * tired - 0.40f * faint);
        q.restless = soft(0.11f + 0.60f * T(JUMPY, .52f) + 0.45f * T(IMPULSE, .64f) - 0.45f * T(PATIENT, .28f) - 0.35f * T(FOCUS, .50f) + 0.25f * T(VIGOUR, .62f) + 0.40f * up + 0.20f * emo[BOREDOM] - 0.35f * tired - 0.25f * faint);
        why.state(q, valence(), clock);
    }
    // what it believes of the hand and how far it relies on it are one thing seen from two sides
    belief[B_HAND_CRUEL] = std::max(std::min(belief[B_HAND_CRUEL], 1 - 0.95f * std::max(trust, 0.f)), -0.9f * std::min(trust, 0.f));
    belief[B_HAND_KIND] = std::min(std::max(belief[B_HAND_KIND], 0.85f * std::max(trust, 0.f)), 1 + 0.9f * std::min(trust, 0.f));
    float awake = phys[AWAKE];
    // Attention: tired, old, sick or bled-out minds take in less at a time.
    float cap = (0.55f + 0.7f * trait[FOCUS]) * (0.4f + 0.6f * awake) * (1 - 0.5f * phys[DEMENTIA]) * (1 - 0.35f * phys[FATIGUE]) * (0.5f + 0.5f * c.blood);
    traffic.tick(dt, cap, [&](const Traffic::Episode& e, float w) { appraise(e, w); });

    // Aftershock: what was too much then is felt now.
    if (traffic.flow() == Flow::Aftershock) {
        float k = traffic.debt() * dt * 0.35f;
        add(SADNESS, k * (0.5f + trait[TEARFUL])), add(FEAR, k * trait[COWARD] * 0.8f), add(ANGER, k * trait[TEMPER] * 0.6f);
        phys[TREMOR] = std::max(phys[TREMOR], 0.35f * sat(traffic.debt()));
        phys[CORTISOL] = sat(phys[CORTISOL] + k * 0.2f);
    }

    // ---- standing circumstances press gently all the time
    const float dirty = std::log1p(squalor / 25), starving = starved();
    float filth = std::max({c.dirt, c.dirtOnMe, sat(0.40f * dirty)}) * trait[CLEAN];
    emo[DISGUST] = approach(emo[DISGUST], std::max(emo[DISGUST], 0.55f * filth), 0.25f, dt);
    if (c.place == AT_PIT) emo[DESPAIR] = approach(emo[DESPAIR], std::max(emo[DESPAIR], mood[DESPAIR]), 0.1f, dt);
    if (c.held) add(FEAR, dt * 0.10f * dread() * (1 - emo[DESPAIR]));
    // anticipation: the nearer the hand, the more it matters what hands have meant so far
    if (c.handDistance < 0.16f && !c.held) {
        float near = 1 - c.handDistance / 0.16f;
        float exp = expects(C_HAND, O_PAIN) + 0.5f * belief[B_HAND_CRUEL] - 0.6f * expects(C_HAND, O_CARE) - 0.4f * belief[B_HAND_KIND];
        if (exp > 0 && !c.handThreat) {}                            // a hand that only rests there is just a hand
        else if (exp > 0) add(FEAR, dt * near * exp * 1.3f * (0.5f + trait[COWARD]) * (1 - 0.7f * emo[DESPAIR]));
        else add(HOPE, -dt * near * exp * 0.7f);
    }
    if (c.naked) {
        float used = std::min(nakedDays / 20.f, 1.f);
        emo[SHAME] = approach(emo[SHAME], std::max(emo[SHAME], trait[SHAMEFUL] * (1 - trait[BRAVADO] * 0.7f) * (1 - 0.85f * used) * (0.35f + 0.4f * (c.watched ? 1.f : 0.3f))), 0.8f, dt);
    }

    // the state it lives in: every reason for stress adds to it, second by second, and only where there is none does it wear off again
    hunger += dt / 60;
    {
        const float up = (0.055f * dirty * (0.4f + 0.8f * trait[CLEAN]) + 0.045f * starving + 0.050f * emo[PANIC] + 0.020f * emo[FEAR] + 0.050f * std::max(painTotal() - 0.3f, 0.f) + 0.012f * emo[LONELY] + 0.014f * emo[SHAME] +
                          0.016f * emo[GRIEF] + (blind ? 0.10f : 0.f)) * (1.25f - 0.5f * trait[RESILIENT]);
        if (up > 0.02f) stress += dt * (up - 0.012f);
        else if (!blind) ease(dt * (c.asleep ? 0.05f : 0.018f) * (0.6f + trait[RESILIENT] + 0.8f * emo[JOY]));
        const float s = strain();
        if (s > 0.15f) {
            auto press = [&](Emo e, float v) { v = std::min(v, 0.88f); if (emo[e] < v) emo[e] = approach(emo[e], v, 0.12f, dt); };
            press(SADNESS, 0.30f * s * (0.35f + trait[TEARFUL])), press(FEAR, 0.24f * s * (0.35f + trait[COWARD])), press(ANGER, 0.27f * s * (0.25f + trait[TEMPER])), press(DISTRESS, 0.24f * s);
            for (Emo e : {JOY, HOPE, INTEREST}) emo[e] = std::max(0.f, emo[e] - dt * 0.05f * s * emo[e]);
            if (s > 1) mood[DESPAIR] = sat(mood[DESPAIR] + dt * 0.0007f * (s - 1) * (1.2f - trait[RESILIENT]));
            phys[SLEEPDEBT] = sat(phys[SLEEPDEBT] + dt * 0.0005f * s), phys[CORTISOL] = sat(phys[CORTISOL] + dt * 0.0016f * s);
        }
    }

    // long after the sleeve is back on, it still feels everybody's eyes
    if (shamed > 0) emo[SHAME] = approach(emo[SHAME], std::max(emo[SHAME], 0.42f * smooth(0, 6, shamed) * (0.35f + 0.65f * sat(c.company * 0.2f)) * (1 - 0.5f * trait[BRAVADO])), 0.25f, dt);

    // ---- emotions die away at their own pace, and get in each other's way
    static const float HALF[EMO_COUNT] = {9, 4, 5, 14, 7, 22, 12, 40, 90, 14, 40, 7, 25, 25, 30, 30, 60, 8, 12, 400};
    for (size_t i = 0; i < EMO_COUNT; i++) {
        float hl = HALF[i];
        if (i == ANGER || i == RAGE) hl *= 0.6f + 1.2f * trait[GRUDGE] * trait[TEMPER];
        if (i == FEAR || i == PANIC) hl *= 1.5f - trait[RESILIENT];
        if (i == SADNESS || i == GRIEF) hl *= 0.6f + trait[TEARFUL];
        if (i == DESPAIR && c.place == AT_PIT) hl *= 3;
        float base = std::min(mood[i] * 0.6f, 0.5f);
        emo[i] = base + (emo[i] - base) * std::exp2(-dt / hl);
    }
    auto inhibit = [&](Emo by, Emo of, float k) { emo[of] = std::max(0.f, emo[of] - dt * k * emo[by] * emo[of]); };
    inhibit(FEAR, JOY, 1.4f), inhibit(PANIC, JOY, 4), inhibit(PANIC, SWAGGER, 4), inhibit(DISTRESS, JOY, 3), inhibit(RAGE, FEAR, 0.7f), inhibit(RAGE, SHAME, 1), inhibit(JOY, SADNESS, 0.6f);
    inhibit(DESPAIR, ANGER, 0.9f), inhibit(DESPAIR, RAGE, 1.4f), inhibit(DESPAIR, HOPE, 0.8f), inhibit(DESPAIR, PANIC, 0.8f), inhibit(HOPE, DESPAIR, 0.25f), inhibit(FEAR, BOREDOM, 3), inhibit(PANIC, SHAME, 1.5f);
    inhibit(PANIC, RAGE, 0.8f * trait[COWARD]), inhibit(RAGE, PANIC, 0.9f * trait[TEMPER]), inhibit(FEAR, INTEREST, 1), inhibit(FEAR, ENVY, 1.5f);
    if (quiet && !snapped) suppressed = std::max(0.f, suppressed - dt * 0.0004f);

    // ---- white crumbs, too many too quickly: on top of the world, afraid of nothing, hurt by little
    white = white * std::exp2(-dt / 55.f);
    high = approach(high, smooth(4.0f, 9.0f, white), white > 4 ? 0.5f : 0.022f, dt);
    if (high > 0.02f) {
        for (auto [e, v] : {std::pair{JOY, 0.95f}, {SWAGGER, 1.f}, {CONTEMPT, 0.45f}}) emo[e] = approach(emo[e], std::max(emo[e], v * high), 1.2f, dt);
        for (Emo e : {FEAR, PANIC, SADNESS, SHAME, DESPAIR, GRIEF, BOREDOM}) emo[e] = std::max(0.f, emo[e] - dt * 0.9f * high * emo[e]);
    }

    // ---- the course of the present pain
    if (ordeal.kind != Ache::None && (ordeal.t += dt) > ordeal.span) ordeal = {};

    // ---- body
    float pt = painTotal();
    // Pain adds up. Past what this one can take it faints, and is spared for a while.
    torment = std::max(0.f, torment + dt * (0.055f * std::max(pt - 0.62f, 0.f) * (0.6f + trait[PAINFUL]) - 0.010f - 0.02f * (1 - pt)));
    // Hardly anybody is let off that way: most go through it awake, to the end.
    const float bears = 1.10f + 0.80f * trait[RESILIENT] - 0.15f * trait[PAINFUL] + 0.25f * phys[ADRENALINE] + 0.4f * high - 0.70f * (1 - c.blood);
    if (swoon <= 0 && torment > std::max(bears, 0.55f) && !(ordeal.tier() >= 4 && ordeal.t < 2.6f + 4.5f * trait[RESILIENT])) swoon = rng.range(4.f, 13.f) * (1.3f - 0.6f * trait[RESILIENT]), torment = 0.1f;
    if (swoon > 0 && (swoon -= dt) <= 0) phys[SHOCK] *= 0.6f, ordeal = {};
    float drive = sat(0.75f * emo[PANIC] + 0.55f * emo[FEAR] + 0.75f * emo[RAGE] + 0.3f * emo[ANGER] + 0.45f * pt + 0.25f * emo[JOY] + 0.3f * emo[SHAME]);
    phys[ADRENALINE] = approach(phys[ADRENALINE], drive * 0.75f, phys[ADRENALINE] > drive ? 0.12f : 0.9f, dt);
    phys[CORTISOL] = approach(phys[CORTISOL], 0.08f + 0.35f * traffic.debt() * 0.33f + 0.34f * need[N_PRIVACY], 0.004f, dt);
    phys[BLOOD] = c.blood;
    float loss = 1 - c.blood;
    phys[SHOCK] = approach(phys[SHOCK], sat((loss - 0.28f) * 2.2f + (pt - 0.8f) * 0.6f), 0.25f, dt);
    phys[PRESSURE] = approach(phys[PRESSURE], sat(0.5f + 0.35f * phys[ADRENALINE] - 0.9f * loss), 0.6f, dt);
    phys[HEART] = approach(phys[HEART], sat(0.28f + 0.62f * phys[ADRENALINE] + 0.35f * loss - 0.4f * phys[SHOCK] - 0.12f * emo[DESPAIR]), 0.9f, dt);
    phys[BREATH] = approach(phys[BREATH], sat(0.24f + 0.6f * phys[ADRENALINE] + 0.3f * emo[PANIC] + 0.2f * pt), 1.2f, dt);
    phys[ENDORPHIN] = approach(phys[ENDORPHIN], sat(pt * 0.8f), 0.05f, dt);
    phys[FATIGUE] = sat(phys[FATIGUE] + dt * (0.0025f * drive * (c.held ? 1.8f : 1.f) - 0.0016f * (1 - drive)) * (1.2f - 0.6f * trait[VIGOUR]));
    float nerves = sat(0.75f * emo[FEAR] + 1.1f * emo[PANIC] + 0.35f * emo[RAGE] + 0.35f * pt + 0.25f * emo[SHAME]) * (1 - 0.5f * emo[DESPAIR]);
    phys[TREMOR] = approach(phys[TREMOR], std::max(nerves, 0.25f * phys[INFECTION] + 0.2f * phys[STIFFNESS]), nerves > phys[TREMOR] ? 3.f : 0.7f, dt);
    phys[SWEAT] = approach(phys[SWEAT], sat(0.7f * phys[ADRENALINE] + 0.3f * phys[INFECTION] - 0.2f), 0.10f, dt);
    float cry = sat((0.9f * emo[SADNESS] + 0.8f * emo[GRIEF] + 0.75f * pt + 0.5f * emo[PANIC] + 0.3f * emo[FEAR] + 0.35f * emo[SHAME]) * (0.45f + 0.95f * trait[TEARFUL]) - 0.22f) * (1 - 0.4f * emo[RAGE]);
    // Nobody weeps for ever: after a while there are no tears left, and it takes minutes until there are again.
    if (dry > 0) dry -= dt, wept = 0;
    else if (!weeper) {
        wept = sat(wept + dt * (phys[TEARS] > 0.12f ? std::max(phys[TEARS], 0.35f) / (8 + 15 * trait[TEARFUL]) : -1 / 60.f));
        if (wept >= 1) dry = rng.range(150.f, 420.f) * (1.3f - 0.6f * trait[TEARFUL]);
    }
    cry *= dry > 0 ? (ordeal.tier() >= 4 ? 0.45f : 0.04f) : 1 - 0.5f * smooth(0.6f, 1, wept);
    phys[TEARS] = approach(phys[TEARS], cry, cry > phys[TEARS] ? 1.7f : 0.26f, dt);
    phys[NAUSEA] = approach(phys[NAUSEA], sat(0.5f * phys[INFECTION] + 0.35f * emo[DISGUST] - 0.15f), 0.2f, dt);
    phys[INFLAMED] = approach(phys[INFLAMED], sat(c.openWounds * 0.8f + phys[INFECTION] * 0.5f), 0.02f, dt);
    float faint = sat((loss - 0.52f) * 3) + sat(phys[SHOCK] - 0.85f) * 1.2f;
    float target = sat(1 - faint - 0.35f * phys[INFECTION] - 0.3f * phys[FATIGUE] * (1 - phys[ADRENALINE]) - 0.25f * phys[DEMENTIA]);
    if (traffic.flow() == Flow::Dissociated) target = std::min(target, 0.45f);
    if (c.asleep) target = std::min(target, 0.10f), phys[FATIGUE] = std::max(0.f, phys[FATIGUE] - dt * 0.012f), phys[SLEEPDEBT] = std::max(0.f, phys[SLEEPDEBT] - dt * 0.006f);
    if (swoon > 0) target = 0;
    phys[AWAKE] = approach(awake, target, swoon > 0 ? 7.f : awake < 0.4f && !c.asleep ? 0.45f : 0.6f, dt);
    static const float HEAL[PART_COUNT] = {.05f, .05f, .06f, .05f, .05f, .06f, .05f, .05f, .05f, .06f, .06f, .03f};
    for (size_t i = 0; i < PART_COUNT; i++) {
        // open wounds keep aching; blunt pain fades
        pain[i] = std::max(0.f, pain[i] - dt * HEAL[i] * (1.1f - 0.8f * c.openWounds) * (0.3f + pain[i]));
    }

    for (auto& t : cueTrace) t = std::max(0.f, t - dt / 6);

    // ---- nobody stays without any will for ever: time helps, and gladness helps a great deal more
    if (emo[DESPAIR] > 0.02f && c.place != AT_PRESS && pt < 0.6f)
        lift(dt * ((0.35f + 0.65f * trait[RESILIENT]) / 420 + 0.030f * emo[JOY] + 0.016f * emo[RELIEF] + 0.012f * emo[HOPE]) * (c.place == AT_PIT ? 0.45f : 1.f));
    if (emo[DESPAIR] > 0.65f) sunken = true;
    else if (sunken && emo[DESPAIR] < 0.42f) sunken = false, kindled = true, phys[FATIGUE] *= 0.6f, add(HOPE, 0.25f), add(RELIEF, 0.10f);

    // ---- needs build up on their own
    auto grow = [&](Need n, float to, float rate) { need[n] = approach(need[n], sat(to), rate, dt); };
    grow(N_SAFETY, 0.9f * emo[FEAR] + emo[PANIC] + 0.4f * pt, 0.5f);
    grow(N_SHIPPING, (0.45f + 0.5f * trait[GREED]) * (c.place == AT_HOME ? 0.25f : 1.f) * (1 - 0.7f * emo[DESPAIR]), 0.05f);
    grow(N_CLEAN, trait[CLEAN] * (0.8f * std::max(c.dirtOnMe, c.dirt) + 0.2f) + 0.25f * dirty, 0.05f);
    grow(N_COVER, c.naked ? emo[SHAME] + 0.2f : 0, 0.8f);
    grow(N_REST, phys[FATIGUE] * 0.8f + 0.3f * trait[LAZY] + 0.4f * phys[SLEEPDEBT], 0.03f);
    grow(N_COMPANY, (0.2f + 0.5f * trait[SOCIAL] + 0.4f * social) * (1 - sat(c.company * 0.4f)) * (1 - 0.6f * sat(starving)) + 0.3f * emo[LONELY] + (0.15f + 0.30f * trait[TALKATIVE] + 0.20f * trait[SOCIAL]) * (1 - 0.5f * sat(starving)), 0.02f);      // in company, too, one wants to be spoken with
    grow(N_STATUS, 0.7f * trait[DOMINANT] * (1 - belief[B_WORTH]) + 0.4f * emo[ENVY], 0.03f);
    grow(N_NOVELTY, emo[BOREDOM] * 0.8f + 0.3f * trait[CURIOUS], 0.03f);
    grow(N_FOOD, (1 - belief[B_FED]) * (0.3f + 0.5f * trait[GREED]) + 0.5f * emo[CRAVING] + 0.6f * starving, 0.05f);
    // everybody wants a corner of its own; glass on all sides means there is none
    float exposed = (0.40f + 0.35f * trait[TOUCHY] + 0.15f * trait[SHAMEFUL] + 0.10f * trait[CLAUSTRO]) * (0.65f + 0.35f * sat(c.company * 0.12f) + (c.watched ? 0.15f : 0.f)) * (1 - 0.6f * trait[SOCIAL] * social);
    grow(N_PRIVACY, exposed * (1 - c.privacy), c.privacy > 0.3f ? 0.06f : 0.02f);
    grow(N_FREEDOM, (0.5f * trait[STUBBORN] + 0.4f * trait[CLAUSTRO]) * (c.held ? 1.2f : 0.5f), 0.1f);

    // moods follow emotions over many minutes
    for (size_t i = 0; i < EMO_COUNT; i++) mood[i] = approach(mood[i], emo[i], i == DESPAIR ? 0.004f : 0.0012f, dt);
    for (auto* arr : {&emo, &mood})
        for (float& x : *arr) x = std::isfinite(x) ? sat(x) : 0;
    for (float& x : phys) x = std::isfinite(x) ? sat(x) : 0;
}

void Mind::night(const Context& c) {
    // A day's worth of settling: strong things fade to moods, moods to character.
    for (size_t i = 0; i < EMO_COUNT; i++) emo[i] *= i == DESPAIR || i == GRIEF ? 0.85f : 0.3f, mood[i] *= i == DESPAIR ? 0.985f : 0.93f;
    for (float& p : pain) p *= 0.6f;
    phys[FATIGUE] *= 0.35f, phys[SLEEPDEBT] = sat(phys[SLEEPDEBT] + 0.2f * mood[FEAR] - 0.15f), phys[ADRENALINE] = 0.1f, phys[CORTISOL] *= 0.8f, phys[TREMOR] *= 0.3f, phys[TEARS] = 0;
    ordeal = {}, torment = 0, swoon = 0, wept = dry = 0, white = high = 0;
    traffic.clear();
    annals.night(trait[RESILIENT]);
    belief[B_FED] = std::max(0.f, belief[B_FED] - 0.12f);
    belief[B_WATCHED] *= 0.7f;
    if (c.naked) nakedDays += 0.6f + 0.8f * trait[BRAVADO];
    else nakedDays = std::max(0.f, nakedDays - 0.4f);
    for (float& h : habit) h *= 0.97f;
    // living together teaches, slowly: nothing much before some twenty months
    if (c.months > 0) social = std::max(social, 0.85f * smooth(14, 44, c.months) * (0.4f + 0.6f * trait[SOCIAL]) + 0.03f * sat(c.months / 14));
    if (c.place == AT_PIT) {
        mood[DESPAIR] = sat(mood[DESPAIR] + 0.012f * (1.2f - trait[RESILIENT]) * (1 - 0.6f * social));
        mood[ANGER] = sat(mood[ANGER] + 0.01f * trait[TEMPER]);
        belief[B_CLEANING_SHIPS] = sat(belief[B_CLEANING_SHIPS] + 0.01f * trait[DUTIFUL] + 0.004f * trait[CLEAN]);
    }
    misdeed = std::max(0.f, misdeed - 0.15f), shamed = std::max(0.f, shamed - 1), trust *= trust < 0 ? 0.985f : 0.998f, handWas = trust;
    for (auto& r : relations) r.like = clampf(r.like + 0.01f * social + 0.02f * r.bond, -1, 1), r.fear *= 0.97f, r.bond *= 0.997f;
}

// ------------------------------------------------------------------------------------------------------- derived
float Mind::painTotal() const {
    float m = 0, s = 0;
    for (float p : pain) m = std::max(m, p), s += p;
    return sat(m + 0.12f * (s - m));
}
float Mind::arousal() const { return sat(0.7f * phys[ADRENALINE] + 0.4f * emo[PANIC] + 0.3f * emo[RAGE] + 0.2f * emo[JOY]); }
float Mind::valence() const {
    float p = emo[JOY] + 0.7f * emo[HOPE] + 0.6f * emo[RELIEF] + 0.4f * emo[SWAGGER] + 0.2f * emo[INTEREST];
    float n = emo[FEAR] + emo[PANIC] + emo[DISTRESS] + 0.8f * emo[ANGER] + emo[RAGE] + 0.7f * emo[SHAME] + 0.7f * emo[DISGUST] + emo[SADNESS] + emo[GRIEF] + emo[DESPAIR];
    return clampf(p - n * 0.7f, -1, 1);
}
float Mind::resistance() const {
    float will = 0.55f * emo[FEAR] + 1.0f * emo[PANIC] + 0.95f * emo[RAGE] + 0.35f * emo[ANGER] + 0.35f * emo[SHAME] + 0.25f * trait[STUBBORN] * need[N_FREEDOM];
    float giveUp = std::pow(1 - 0.96f * emo[DESPAIR], 1.6f);
    float body = (0.35f + 0.65f * trait[VIGOUR]) * (1 - 0.6f * phys[FATIGUE]) * (0.25f + 0.75f * phys[BLOOD]) * (1 - 0.6f * phys[STIFFNESS]) * phys[AWAKE];
    float stun = traffic.flow() == Flow::Frozen ? 0.15f : traffic.flow() == Flow::Dissociated ? 0.03f : 1;
    float polite = quiet && !snapped ? 0.45f + 0.55f * emo[PANIC] : 1;
    // fear does not make all of them fight: some turn to stone, some to rubber
    const Nerve n = nerve();
    float way = n == Nerve::Run ? 1.25f : n == Nerve::Freeze ? 0.40f + 0.5f * emo[RAGE] : n == Nerve::GiveUp ? 0.25f + 0.5f * emo[RAGE] : 0.95f;
    return sat(will * giveUp * body * stun * polite * way * 1.55f + 0.35f * phys[AWAKE] * (ordeal.tier() >= 3 ? ordeal.left() * ordeal.force : 0.f));
}
float Mind::show(Emo e) const {
    float x = emo[e];
    float hot = sat(0.6f * emo[PANIC] + 0.5f * painTotal() + 0.5f * emo[RAGE]);      // strong feeling breaks through
    if (quiet && !snapped) {
        float crack = sat(0.55f * emo[PANIC] + 0.6f * painTotal());                  // only terror and pain get past the good manners
        static const float HIDE[EMO_COUNT] = {.45f, .2f, .3f, .85f, .7f, .25f, .6f, .45f, .3f, .45f, .3f, .3f, .9f, .95f, .98f, .8f, .7f, .1f, .8f, .4f};
        return x * (1 - HIDE[e] * trait[POLITE] * (1 - crack));
    }
    float amp = 0.75f + 0.5f * trait[DRAMA];
    if (e == FEAR && hot < 0.4f) amp *= 1 - 0.4f * trait[BRAVADO];                    // tough talk covers small fears
    // ageing and exhaustion flatten the face
    amp *= 1 - 0.55f * phys[STIFFNESS] - 0.25f * phys[FATIGUE];
    return sat(x * amp);
}
Emo Mind::dominant() const {
    size_t b = 0;
    for (size_t i = 1; i < EMO_COUNT; i++)
        if (emo[i] > emo[b]) b = i;
    return Emo(b);
}
bool Mind::sane() const {
    auto ok = [](float x) { return std::isfinite(x) && x >= -1e-4f && x <= 1.0001f; };
    for (float x : trait) if (!ok(x)) return false;
    for (float x : phys) if (!ok(x)) return false;
    for (float x : pain) if (!ok(x)) return false;
    for (float x : emo) if (!ok(x)) return false;
    for (float x : mood) if (!ok(x)) return false;
    for (float x : belief) if (!ok(x)) return false;
    for (float x : need) if (!ok(x)) return false;
    for (const auto& a : assoc)
        for (float x : a) if (!std::isfinite(x) || x < -0.31f || x > 1.01f) return false;
    if (!(trust >= -1.001f && trust <= 1.001f) || !(shamed >= 0)) return false;
    if (!(torment >= 0) || !(wept >= 0 && wept <= 1) || !std::isfinite(dry) || !(high >= 0 && high <= 1.001f) || !(white >= 0) || !std::isfinite(swoon)) return false;
    return traffic.load() >= 0 && traffic.load() <= 2.51f && traffic.debt() >= 0 && traffic.debt() <= 3.01f && traffic.waiting() <= Traffic::QUEUE;
}
}  // namespace mind
