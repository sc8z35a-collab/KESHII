// Written by tools/state/gen.py: what a save file of this version consists of. Do not edit.
#pragma once
static const char SAVE_NAMES[] =
R"~(S Game io 82392 money:i4 day:i4 wage:i4 extraTally:i4 food:f4 drink:f4 house:i4 feeder:b1 feederWhite:f4 feederBlack:f4 jarWhite:f4 jarBlack:f4 noodles:i4 drinks:i4 needles:i4 chips:i4 blades:i4 putties:i4 leads:i4 bales:i4 mikans:i4 cupsN:i4 cupsD:i4 pod:b1 heater:b1 heatOn:b1 plugged:b1 plugP_:#vec3 mop:b1 soap:f4 pellets:i4 drape:b1 camera:b1 annex:b1 blend:f4 coats:Vi4 pocket:VP@Actor returning:VP@Actor parcels:V@Parcel tally:#Tally carton:@Carton career:@Career abroad:V@Abroad shelf:V@Listing glove:f4 routine:A9,A9,f4 auditIn:f4 suspicion:f4 clock:f4 eye_:@Viewpoint sense:f4 hour_:f4 due_:b1 site_:i4 mount:b1 nextId:i4 factory:@Stage pit:@Stage home:@Stage rng:#Rng saved:i1 soundOn:b1 buzzOn:b1 lodgers:VP@Actor notes:V@Note outAt:f4 larder:f4 hunt:b1 stood_:b1
S vec3 raw 12 x@0:f4 y@4:f4 z@8:f4
S Actor io 31592 e:@Eraser place:i1 slot:i4 visits:i4 passed:b1 escapee:b1 homeOwned:b1 will:@will::Will tale:#Tale item:i4 gang:i4 crewKind_:u1 crewRank:u1 merit:f4 drill:f4 purse:#vec2 relic:i4 packBits:V@Bit packLoose:V@Loose bolted:b1 pinned:b1 reunion:f4 step:u1 wise:f4 restP:#vec3 restQ:#quat loss:@Loss mate:i4 vow:i4 turf:@Turf putty:i4 rag:i4 lore:u4 leads:i4 ammo:i4 loaded:i4 wants:i4 gifts:u4 gifted:i4 dying:f4 farewell:b1 belly:f4 bladder:f4 burn:f4 bind:u1 pacts:V#Pact ken:V#Ken past:V@Moment album:V@Portrait voiced:V#Actor::Voiced heardLog:V#Actor::Voiced tidings:V@life::Tiding cheat:i4 payback:i4 wowed:Vi4 fused:i4 fuseLead:b1 fuseAt:#vec3 fuseQ:#quat lodger:b1 stray:b1 loud:b1 oath:@Oath dear:@life::Dear keep:@life::Keep atlas:@life::Atlas aims:@life::Aims tour:@life::Tour sold:b1 seeks:i4 turnedDown:i4 unheard:u1 stole:u1 toldHim:A55,u4 ways:@Ways
S Eraser io 17456 id:i4 seed:u8 mind:@mind::Mind shape:f4 tough:f4 pull:f4 pure:f4 mouldDef:#vec4 look:#Look wound:A4,#Wound nick:A6,#Nick hole:V#Hole hits:i4 arm:A2,#Limb eye:A2,#Eye band:A3,#Band dent:A6,#Dent gash:A6,#Gash toll:#Toll germs:f4 virus:f4 health:@plague::Health sealed:f4 sleeve:#Sleeve dirt:f4 wear:f4 mould:f4 rot:f4 grey:f4 bruise:f4 crack:f4 blood:f4 inner:f4 mouth:f4 eyes:f4 volume:f4 fatalLoss:f4 dead:b1 deadDays:f4 age:f4 life:f4 healthy:f4 fedDays:f4 black:f4 months:f4 ill:f4 demented:b1 joined:i4 seenShape:f4 seenTough:f4 seenPull:f4 lo:#vec3 hi:#vec3 breed:i4 organs:@anat::Body leak:f4 pool:f4
S mind::Mind io 15152 trait:A44,f4 phys:A24,f4 pain:A12,f4 emo:A20,f4 mood:A20,f4 belief:A16,f4 need:A11,f4 quirk:A16,f4 assoc:A17,A5,f4 habit:A157,f4 memory:A32,#mind::Memory memoryAt:i4 relations:V#mind::Relation rng:#Rng quiet:b1 snapped:b1 suppressed:f4 social:f4 nakedDays:f4 misdeed:f4 clock:f4 wept:f4 dry:f4 weeper:b1 contrary:b1 trust:f4 hand:#mind::Trust handWas:f4 shamed:f4 grip:f4 bent:A5,f4 self:i4 stress:f4 hunger:f4 squalor:f4 traffic:@mind::Traffic annals:@mind::Annals
S mind::Memory raw 12 what@0:i1 valence@1:i1 weight@2:u1 who@4:i2 day@8:i4
S mind::Relation raw 100 id@0:i4 like@4:f4 fear@8:f4 respect@12:f4 known@16:f4 owes@20:f4 bond@24:f4 shared@28:i4 kin@32:b1 heat@36:f4 ire@40:f4 named@44:b1 trust@48:#mind::Trust harm@60:f4 hurt@64:f4 help@68:f4 helped@72:f4 tHarm@76:f4 tHurt@80:f4 tHelp@84:f4 tHelped@88:f4 rue@92:f4 sorry@96:b1 eased@97:b1
S mind::Trust raw 12 pts@0:f4 held@4:f4 proofs@8:u1 tie@9:i1
S Rng raw 8 s@0:u8
S mind::Traffic io 1272 load_:f4 debt_:f4 flowT_:f4
S mind::Annals io 1176 log:V#mind::Trace regard:V#mind::Regard dread:A4,A32,f4 home:A4,A32,f4 scar:A24,f4 lived:u4
S mind::Trace raw 24 at@0:u4 who@4:i4 whom@8:i4 from@12:i4 what@16:u1 valence@17:i1 weight@18:u1 place@19:u1 src@20:u1 end@21:u1 times@22:u1 recalls@23:u1
S mind::Regard raw 24 id@0:i4 good@4:f4 bad@8:f4 first@12:u4 last@16:u4 n@20:u4
S vec4 raw 16 x@0:f4 y@4:f4 z@8:f4 w@12:f4
S Look raw 68 iris@0:#vec3 spacing@12:f4 eye@16:f4 mouthY@20:f4 faceY@24:f4 nose@28:f4 lips@32:f4 lids@36:f4 brow@40:f4 tint@44:#vec3 voice@56:f4 throat@60:i4 rasp@64:f4
S Wound raw 48 n@0:#vec3 d@12:f4 full@16:f4 depth@20:f4 jag@24:f4 healed@28:f4 grey@32:f4 fresh@36:f4 bleed@40:f4 days@44:f4
S Nick raw 40 c@0:#vec3 r@12:f4 r0@16:f4 raw@20:f4 healed@24:f4 grey@28:f4 fresh@32:f4 bleed@36:f4
S Hole raw 32 at@0:#vec3 n@12:#vec3 bleed@24:f4 healed@28:f4
S Limb raw 56 cut@0:f4 stump@4:f4 healed@8:f4 grey@12:f4 fresh@16:f4 bleed@20:f4 days@24:f4 len@28:f4 dirt@32:f4 blood@36:f4 dried@40:f4 sore@44:f4 harm@48:f4 nerve@52:f4
S Eye raw 16 gone@0:b1 bleed@4:f4 healed@8:f4 hurt@12:f4
S Band raw 24 y@0:f4 h@4:f4 tilt@8:f4 soak@12:f4 days@16:f4 pattern@20:i4
S Dent raw 36 c@0:#vec3 n@12:#vec3 r@24:f4 depth@28:f4 set@32:f4
S Gash raw 56 c@0:#vec3 t@12:#vec3 n@24:#vec3 half@36:f4 depth@40:f4 healed@44:f4 fresh@48:f4 bleed@52:f4
S Toll raw 36 brain@0:f4 daze@4:f4 late@8:f4 worn@12:f4 strain@16:f4 vigor@20:f4 folly@24:f4 untended@28:f4 cause@32:u2
S plague::Health io 100 load:A6,f4 guard:A6,f4 high:A6,f4 skin:A6,f4 had:u1
S Sleeve raw 160 pattern@0:i4 wear@4:f4 dirt@8:f4 wet@12:f4 torn@16:f4 crumple@20:f4 shift@24:f4 loose@28:f4 lost@32:f4 germs@36:A6,f4 holes@60:i4 hole@64:A6,#vec4
S anat::Body io 488 lost:A56,u8 oxygen:f4 sunk:A2,f4 poison:f4 spill:f4 gone:f4 pump:f4 air:f4 why:u2
S will::Will io 3808 skill:@will::Skill tired:A127,f4 often:A127,f4 grown:A30,f4 wishes:A4,#will::Yearning insights:V@will::Insight later:V@will::Errand brought:u4 could:A127,f4
S will::Skill io 24 all:V#will::Lesson
S will::Lesson raw 16 deed@0:u1 place@1:u1 how@2:u1 n@3:u1 who@4:i4 win@8:f4 at@12:u4
S will::Yearning raw 108 what@0:i1 state@1:i1 big@2:b1 told@3:b1 who@4:i4 thing@8:i4 place@12:u1 power@16:f4 born@20:u4 last@24:u4 tries@28:u2 fails@30:u2 plans@32:u2 waits@36:f4 got@40:u4 gotAt@44:u4 shut@48:A4,i2 shutAt@56:u1 may@57:b1 why@60:#mind::Trace plan@84:#will::Plan
S will::Plan raw 24 step@0:A5,i2 n@10:i1 at@11:i1 with@12:i4 hope@16:f4 made@20:u4
S will::Insight io 44 kind:i1 told:b1 who:i4 deed:u1 force:f4 why:#mind::Trace at:u4
S will::Errand io 20 deed:u1 tries:u1 who:i4 thing:i4 born:u4 weight:f4
S Tale raw 16 what@0:i1 about@4:i4 charge@8:f4 hops@12:i4
S vec2 raw 8 x@0:f4 y@4:f4
S Bit io 1304 s:@Severed id:i4 days:f4 keeper:i4 restP:#vec3 restQ:#quat
S Severed io 1248 kind:i4 owner:i4 seed:u8 wound:A4,#Wound nick:A6,#Nick dent:A6,#Dent gash:A6,#Gash mouldDef:#vec4 seedF:f4 side:i4 from:f4 armLen:f4 grey:f4 dirt:f4 rot:f4 tint:#vec3 lo:#vec3 hi:#vec3 volume:f4 pattern:i4 sleeve:#Sleeve
S quat raw 16 x@0:f4 y@4:f4 z@8:f4 w@12:f4
S Loose io 216 s:#Sleeve id:i4 owner:i4 seed:u8 restP:#vec3 restQ:#quat
S Loss io 28 stage:i1 path:i1 who:i4 killer:i4 depth:f4 checks:i4 days:i4
S Turf io 40 on:b1 at:#vec3 had:f4 two:b1 other:#vec3 site:i4
S Pact raw 52 kind@0:i1 to@4:i4 ml@8:f4 about@12:i4 what@16:i4 left@20:f4 asked@24:f4 strikes@28:i4 thing@32:i4 at@36:#vec3 reach@48:f4
S Ken raw 64 kind@0:i1 saw@1:b1 id@4:i4 what@8:i4 from@12:i4 n@16:u2 day@20:i4 when@24:f8 at@32:#vec3 too@44:A4,i4 tooAt@60:u1
S Moment io 136 wound:b1 kind:u1 site:u1 place:u1 with:u1 frames:u1 other:i4 at:u4 weight:f4 pitch:f4 org:#vec3 cast:V#Moment::Cast film:Vu1 tells:i4 bites:b1
S Moment::Cast raw 8 id@0:i4 portrait@4:u2 pad@6:u2
S Portrait io 32 id:i4 film:Vu1
S Actor::Voiced raw 16 what@0:u4 to@4:i4 at@8:u4 about@12:i4
S life::Tiding io 60 what:u1 spot:i1 hops:u1 heard:u1 beast:u1 about:i4 from:i4 origin:i4 belief:f4 weight:f4 at:u4 p:#vec3 told:A4,i4
S Oath io 16 what:i4 firm:f4 left:f4
S life::Dear io 84 cloth:i4 toy:i4 kind:i4 ofCloth:f4 ofToy:f4 place:A3,#vec3 ofPlace:A3,f4 thief:i4 gone:u1 since:f4
S life::Keep io 48 how:i1 leg:i1 who:i4 days:i4 rounds:i4 eaten:b1 rite:b1 token:i4
S life::Atlas io 32 all:V@life::Known
S life::Known io 32 spot:i1 site:u1 poi:i2 times:u2 p:#vec3 joy:f4 dread:f4 at:u4
S life::Aims io 44 now:i1 reached:u2
S life::Tour io 104 leg:i1 goal:i2 node:i2 den:i2 plan:u1 party:i4 path:Vu2 step:i4 seen:i4 days:i4 at:#vec3 t:f4 bug:f4 gps:b1 begs:b1
S Ways io 208 customs:V#Ways::Custom regrets:V#Ways::Regret seat:#vec3 seatSite:u1 settled:u1 tests:u1
S Ways::Custom raw 24 with@0:i4 word@4:u1 hand@5:u1 grown@8:f4 at@16:f8
S Ways::Regret raw 28 who@0:i4 site@4:u1 told@5:b1 at@8:#vec3 born@20:u4 weight@24:f4
S Parcel io 72 in:VP@Actor s:f4 wait:f4 whole:f4 wild:b1 counted:b1 bad:b1 paid:i4 seed:f4
S Tally raw 60 boxes@0:i4 bad@4:i4 recycled@8:i4 returned@12:i4 pay@16:i4 extra@20:i4 fineBox@24:i4 fineCruelty@28:i4 fineTheft@32:i4 fineFilth@36:i4 raise@40:i4 rent@44:i4 audit@48:i4 worth@52:f4 promoted@56:b1
S Carton io 20 lid:f4 tape:f4 label:f4 shut:b1 sealed:b1
S Career io 64 merit:f4 pace:f4 boom:f4 boomTo:f4 boomDays:i4 rank:i4 deputy:i4 rents:i4 chair:u1 wish:u1 off:b1 extra:b1 month:i4 boxes:i4 shipped:i4 pitted:i4 recycled:i4 died:i4 days:i4
S Abroad io 24 a:P@Actor left:i4 back:i4 joy:f4 best:b1
S Listing io 32 seed:u8 pattern:i4 price:i4 own:i4 quality:f4 age:f4 gone:b1 sale:b1
S Viewpoint io 20 p:#vec3 yaw:f4 pitch:f4
S Stage io 22048 site:i4 actors:VP@Actor bits:V@Bit loose:V@Loose crumbs:V#Crumbs things:V@Thing cages[0]:@Cage cages[1]:@Cage podThere:b1 podOpen:b1 podP:#vec3 podQ:#quat age:f4 day:i4 rng:#Rng fluids.patches:V@Patch den:@Stage::Den spider:@Stage::Spider heat_:f4 wets:V@life::Wet rovers:VP@Actor beasts:V@life::Beast hunters:V@life::Beast beastId_:i4 communes:V@life::Commune communeId_:i4 plans:V@life::Board::Task threads:V@Stage::Thread
S Crumbs raw 44 p@0:#vec3 ml@12:f4 black@16:b1 food@20:i4 owner@24:i4 rubbed@28:b1 v@32:#vec3
S Thing io 72 kind:i1 id:i4 holder:i4 side:i4 owner:i4 rounds:i4 seed:f4 blood:f4 restP:#vec3 restQ:#quat
S Cage io 36 level:i4 door:b1 window:b1 cloth:b1 latched:b1 seat:f4 owner:A2,i4 hoarder:i4
S Patch io 4668 wet:A16,A24,f4 dried:A16,A24,f4 grime:A16,A24,f4
S Stage::Den io 32 state:i4 at:#vec3 deep:f4 days:i4 masked:b1
S Stage::Spider io 104 there:b1 p:#vec3 web:f4 full:f4 friends:Vi4
S life::Wet io 24 p:#vec3 ml:f4 trace:f4 from:i4
S life::Beast io 104 state:i1 kind:u1 id:i4 family:i4 node:i2 next:i2 home:i2 p:#vec3 yaw:f4 fed:f4 age:f4 size:f4 parent:i4 life:f4
S life::Commune io 256 scale:i1 id:i4 lead:i4 second:i4 born:i4 place:i2 hour:f4 spirit:f4 all:V@life::Commune::Mate barred:Vi4 met:i4 grudge:f4 people:b1 wary:b1 rule:u1 unrest:f4 store:f4 coups:i4 war:@life::War joined:i4 left:i4 dead:i4 book:V@life::Minutes
S life::Commune::Mate io 12 id:i4 missed:u1 told:b1 office:u1 refused:u1
S life::War io 104 aim:i1 step:i1 men:V@life::War::Man freed:Vi4 lead:i4 hits:i4 t:f4 next:f4 stopped:b1 fought:i4 won:i4 lost:i4 saved:i4 stops:i4 last:u1 lastWon:b1
S life::War::Man io 8 id:i4 role:u1 forced:b1 in:b1
S life::Minutes io 80 day:i4 lead:i4 hour:f4 place:i2 people:u1 plan:i1 joined:i4 left:i4 dead:i4 told:V@life::Tiding by:Vi4
S life::Board::Task io 28 plan:i1 poi:i4 yes:f4 at:f4 meet:#vec3
S Stage::Thread io 436 at:u4 c:@Convo
S Convo io 432 who[0]:i4 who[1]:i4 turn:i4 line[0]:@Line line[1]:@Line line[2]:@Line line[3]:@Line n:i4 at:i4 open:b1 turns:i4 budget:i4 done:u4 aim:i4 last:i4 plan:i4 person:i4 thing:i4 price:i4 crime:i4 news:i4 seek:i4 spot:#vec3 named:i4 view:i4 lied:b1 told:b1 going:b1 urged:b1 agreed:b1 struck:b1 sour:b1 rob:b1 blamed:b1 telling:#mind::Trace noted:u4 teller:i4 facts:i4 asked:i4 carry:b1 themeWho:i4 themeSpot:i4 known:i4 themeTone:i1 quizzed:u4 tiding:@life::Tiding matter:i4 spoken:i4 since:i4 query:@Line asker:i4 due:i4 thanked:i4 reply:@Line answering:i4
S Line io 24 move:i1 arg:i4 about:i4 topic:i2 link:i1 subj:i1 spot:i1 so:i1 whom:i4
S Note io 12 id:i4 pattern:i4 goal:u1 hour:u1 minute:u1 back:b1
)~";
