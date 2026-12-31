// Every number the rules depend on. REQUIREMENTS.md refers to these names.
#pragma once

namespace rules {
// ---- a shift
constexpr int BOX_SIZE = 10;            // erasers per carton
constexpr int MIN_BOXES = 3;            // quota: the day may end from here on
constexpr int MAX_BOXES = 35;
constexpr int TRAY_COLS = 5, TRAY_ROWS = 3;
constexpr int BELT_QUEUE = 7;           // erasers waiting in sight
constexpr int POCKET_MAX = 3;           // stolen per day

// ---- pay
constexpr int PAY_START = 240, PAY_MAX = 460;   // yen per box
constexpr int EXTRA_PER_BOX = 60;               // on top, for every box beyond the quota
constexpr int RAISE_STEP = 20, RAISE_EXTRA = 6; // one step after this many good extra boxes
constexpr int FINE_BAD_BOX = 60, FINE_CRUELTY = 200, FINE_THEFT = 500, FINE_FILTH = 100;
constexpr int START_MONEY = 700;
constexpr int HOLIDAY_EXTRA = 90;               // on top of every box made on a day off
constexpr int BOOM_EXTRA = 30;                  // on top of every box while the whole country wants an eraser

// ---- the calendar
constexpr int RENT = 3000, MONTH = 30;          // the company dormitory, taken every thirty days
constexpr int REST_EVERY = 7;                   // every seventh day is free
constexpr int LAST_DAY = 209;                   // the first generation has lived its four years
constexpr int LIFE_SPEED = 7;                   // days an eraser ages while the inspector lives one
constexpr int UNSOLD_FROM = 180, UNSOLD = 3;    // boxes in a month from which on this many come back
constexpr int SALE_DAYS = 3;                    // so long they are sold cheaply before that

// ---- the career: pay is all that changes
constexpr float RANK_AT[3] = {25, 50, 75};      // merit for team leader, trainer, deputy manager; a manager would need 100
constexpr float MERIT_MAX = 99;
constexpr int RANK_RAISE = 30;                  // yen per box with every step
constexpr float CHAIR_MERIT = 96;               // close enough: now somebody from head office sits in the chair
constexpr int CHAIR_DAYS = 12;                  // or after so many days as deputy

// What takes hours in the world - drying, cooling down, clotting through - goes this many times as fast: a minute played is two hours.
constexpr float SLOW = 120;
// ---- trust: stranger, acquaintance, mate, friend, best friend, family, companion for life
constexpr float TRUST_AT[7] = {0, 12, 60, 150, 600, 850, 1600};       // points; between a friend and a best friend lies a long way
constexpr float TRUST_MAX = 2000;
constexpr float FAMILY_DAYS = 10, LIFELONG_DAYS = 30;                  // so long all of it must have held, without a break
constexpr int FAMILY_PROOFS = 3;                                       // different things done for each other in need
constexpr float TRUST_DAY = 600;                                       // seconds awake together that count as one day

// ---- the market
constexpr int SHELF = 10;                       // erasers on offer every day
constexpr float OWN_SHARE = 0.10f;              // of these from the inspector's own boxes
constexpr int ABROAD_MAX = 24;                  // how many of his own are followed on their way
constexpr float BLACKOUT = 0.003f;             // a day: one player in two will ever see it
constexpr float ODD_ONE = 0.006f;               // twins grown together, see-through, two colours: scrap by the rules of the firm
constexpr int LODGERS_MAX = 5;                  // so many find room behind the crates
constexpr float HOT_DAY = 0.15f;                // vinyl goes soft
constexpr float CONTRARY = 0.03f;               // born without the wish to be shipped

// ---- somebody from head office
constexpr int AUDIT_FROM = 16, AUDIT_SPAN = 22; // days between two visits: at least, and how many more at most
constexpr float AUDIT_SECONDS = 34;             // how long he stands there
constexpr int FINE_AUDIT = 250;                 // for each one that points at the inspector and is believed
constexpr int AUDIT_BONUS = 300;                // nobody has anything to say against him, and somebody speaks up for him

// ---- the inspector's body
constexpr float GAUGE_MAX = 100, FOOD_PER_DAY = 40, DRINK_PER_DAY = 30;
constexpr int HOSPITAL = 900;           // collapsing costs this and a lost day

// ---- shop
constexpr int NOODLE_PRICE = 320, DRINK_PRICE = 120, ERASER_PRICE = 700, SLEEVE_PRICE = 40, DISPENSER_PRICE = 4300;
constexpr float NOODLE_FOOD = 60, DRINK_WATER = 20;
constexpr int SLEEVE_KINDS = 20;
constexpr int HOUSE_CAP[4] = {7, 9, 15, 24};
constexpr int HOUSE_PRICE[4] = {0, 500, 3950, 6950};
constexpr float DISPENSER_ML = 1000;
constexpr int NEEDLE_PRICE = 200, NEEDLE_PACK = 10, BLADE_PRICE = 500, COVER_PRICE = 2300;
constexpr int CAMERA_PRICE = 1480, ANNEX_PRICE = 5800;
constexpr int ANNEX_CAP = 7;

// ---- the pistol and the mounting board
constexpr int PELLET_PRICE = 200, PELLET_PACK = 1000, PELLETS_START = 1000;
constexpr float SHOT_WAIT = 0.5f;       // two shots a second
constexpr float PELLET_MM = 0.1f;       // across
constexpr float SHOT_BLEED = 0.42f;     // how strongly one hole bleeds at first

// ---- for them: kneaded eraser, pencil leads
constexpr int PUTTY_PRICE = 100, PUTTY_PACK = 10, LEAD_PRICE = 400, LEAD_PACK = 50;

// ---- what makes life sweeter, or worse: straw (300 g), mandarins in segments, a clear little room for two, a heater
constexpr int BALE_PRICE = 100, MIKAN_PRICE = 70, MIKAN_PACK = 8, POD_PRICE = 300, HEATER_PRICE = 1800;
constexpr int POD_CAP = 2;
constexpr int CUPS = 6;                 // little cups out of one bowl or one bottle
constexpr float CUP_ML = 1.2f;

// ---- to clean with: a mop, broad, for floors and walls, and a bottle that takes off what no water does
constexpr float SPRAY_DROPS = 150;       // a second, out of the bottle of water
constexpr int MOP_PRICE = 800, SOAP_PRICE = 200, GPS_PRICE = 50;
constexpr float SOAP_ML = 500;          // in one bottle
constexpr float SOAP_PER_M = 5;         // so much of it goes for a metre of wiping

// ---- the sweeper of the pit
constexpr int SWEEP_PRICE = 200;

// ---- inspection
constexpr float SHAPE_SECONDS = 1.3f;   // standing on the table until its shape is known
constexpr float THROW_BASE = 0.55f, THROW_SPAN = 0.42f;            // m/s: a lazy flick .. a hard one (speed 6.5 on the glass)
constexpr float PULL_PASS_N = 30;       // the final pull must hold this
constexpr float PULL_BREAK_BASE = 12, PULL_BREAK_SPAN = 60;   // newtons at strength 0 / added at strength 1
constexpr float DAMAGE_OK = 0.12f;      // lost volume the trade repairs before the shops see it

// ---- life (days)
constexpr float YEAR = 365;
constexpr float LIFE_BASE = 4 * YEAR, LIFE_MAX = 6.5f * YEAR, HEALTHY_MAX = 4 * YEAR, HEALTHY_BASE = 2.6f * YEAR;
constexpr float LOSS_FATAL_MIN = 0.22f, LOSS_FATAL_MAX = 0.345f;  // share of the body, differs from one to the next
constexpr float BLOOD_FATAL = 0.30f;
constexpr float HOUR = 180;            // seconds of play in an hour of the clock
constexpr float BLOOD_ML = 2.7f;          // all the blood there is in a whole eraser: a twelfth of its 33.6 ml. More can never come out of it
constexpr float HEAL_MIN_DAYS = 36, HEAL_MAX_DAYS = 330;          // one to ten months, only while fed on crumbs
constexpr float MEAL_ML = 1.6f;                                    // one day's crumbs
constexpr float SOCIAL_FROM_MONTHS = 14, SOCIAL_FULL_MONTHS = 44;

// ---- the pit
constexpr int PIT_CAP = 32;             // beyond this the chute refuses
constexpr int WORKS_CAP = 60;           // alive at one time in the works: on the line, on the trays, in the carton, behind the crates, on the way back up.
                                        // The pit and the home hold what they always held; outside there is no limit, and nothing thins them out
constexpr float GATE_SCORE = 0.62f;     // the lift takes only these back
}  // namespace rules
