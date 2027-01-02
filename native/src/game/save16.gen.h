// What a save file of 0.5 (version 16) consists of. Written once by tools/state/schema.py from its headers; never changes.
#pragma once
static const char SAVE_NAMES_16[] =
R"~(S Game io 27032 money:i4 day:i4 wage:i4 extraTally:i4 food:f4 drink:f4 house:i4 feeder:b1 feederWhite:f4 feederBlack:f4 jarWhite:f4 jarBlack:f4 noodles:i4 drinks:i4 needles:i4 blades:i4 putties:i4 leads:i4 bales:i4 mikans:i4 cupsN:i4 cupsD:i4 pod:b1 heater:b1 pellets:i4 drape:b1 camera:b1 annex:b1 blend:f4 coats:Vi4 pocket:VP@Actor returning:VP@Actor parcels:V@Parcel tally:#Tally carton:@Carton career:@Career abroad:V@Abroad shelf:V@Listing glove:f4 routine:A9,A9,f4 auditIn:f4 suspicion:f4 clock:f4 look:A2,#Gaze nextId:i4 factory:@Stage pit:@Stage home:@Stage rng:#Rng saved:i1 soundOn:b1 buzzOn:b1 lodgers:VP@Actor notes:V@Note outAt:f4 larder:f4 hunt:b1
S Actor io 14752 e:@Eraser place:i1 slot:i4 visits:i4 passed:b1 escapee:b1 homeOwned:b1 will:@will::Will tale:#Tale item:i4 gang:i4 crewKind_:u1 crewRank:u1 merit:f4 drill:f4 purse:#vec2 relic:i4 bolted:b1 pinned:b1 reunion:f4 step:u1 wise:f4 restP:#vec3 restQ:#quat loss:@Loss mate:i4 vow:i4 turf:@Turf putty:i4 rag:i4 lore:u4 leads:i4 ammo:i4 loaded:i4 wants:i4 gifts:u4 gifted:i4 dying:f4 farewell:b1 belly:f4 bladder:f4 burn:f4 bind:u1 pacts:V#Pact ken:V#Ken past:V@Moment album:V@Portrait voiced:A96,#Actor::Voiced voicedAt:i4 cheat:i4 payback:i4 wowed:Vi4 fused:i4 fuseLead:b1 fuseAt:#vec3 fuseQ:#quat lodger:b1 stray:b1 loud:b1 oath:@Oath
S Eraser io 6560 id:i4 seed:u8 mind:@mind::Mind shape:f4 tough:f4 pull:f4 pure:f4 mouldDef:#vec4 look:#Look wound:A4,#Wound nick:A6,#Nick hole:V#Hole hits:i4 arm:A2,#Limb eye:A2,#Eye band:A3,#Band dent:A6,#Dent gash:A6,#Gash toll:#Toll germs:f4 virus:f4 health:@plague::Health sealed:f4 sleeve:#Sleeve dirt:f4 wear:f4 mould:f4 rot:f4 grey:f4 bruise:f4 crack:f4 blood:f4 inner:f4 mouth:f4 eyes:f4 volume:f4 fatalLoss:f4 dead:b1 deadDays:f4 age:f4 life:f4 healthy:f4 fedDays:f4 black:f4 months:f4 ill:f4 demented:b1 joined:i4 seenShape:f4 seenTough:f4 seenPull:f4 lo:#vec3 hi:#vec3 breed:i4
S mind::Mind io 4784 trait:A44,f4 phys:A24,f4 pain:A12,f4 emo:A20,f4 mood:A20,f4 belief:A16,f4 need:A11,f4 quirk:A16,f4 assoc:A17,A5,f4 habit:A157,f4 memory:A32,#mind::Memory memoryAt:i4 relations:V#mind::Relation rng:#Rng quiet:b1 snapped:b1 suppressed:f4 social:f4 nakedDays:f4 misdeed:f4 clock:f4 wept:f4 dry:f4 weeper:b1 contrary:b1 trust:f4 hand:#mind::Trust handWas:f4 shamed:f4 grip:f4 bent:A5,f4 self:i4 traffic:@mind::Traffic annals:@mind::Annals
S mind::Memory raw 12 what@0:i1 valence@1:i1 weight@2:u1 who@4:i2 day@8:i4
S mind::Relation raw 56 id@0:i4 like@4:f4 fear@8:f4 respect@12:f4 known@16:f4 owes@20:f4 bond@24:f4 shared@28:i4 kin@32:b1 heat@36:f4 named@40:b1 trust@44:#mind::Trust
S mind::Trust raw 12 pts@0:f4 held@4:f4 proofs@8:u1 tie@9:i1
S Rng raw 8 s@0:u8
S mind::Traffic io 1272 load_:f4 debt_:f4 flowT_:f4
S mind::Annals io 1176 log:V#mind::Trace regard:V#mind::Regard dread:A4,A32,f4 home:A4,A32,f4 scar:A24,f4 lived:u4
S mind::Trace raw 24 at@0:u4 who@4:i4 whom@8:i4 from@12:i4 what@16:u1 valence@17:i1 weight@18:u1 place@19:u1 src@20:u1 end@21:u1 times@22:u1 recalls@23:u1
S mind::Regard raw 24 id@0:i4 good@4:f4 bad@8:f4 first@12:u4 last@16:u4 n@20:u4
S vec4 raw 16 x@0:f4 y@4:f4 z@8:f4 w@12:f4
S Look raw 68 iris@0:#vec3 spacing@12:f4 eye@16:f4 mouthY@20:f4 faceY@24:f4 nose@28:f4 lips@32:f4 lids@36:f4 brow@40:f4 tint@44:#vec3 voice@56:f4 throat@60:i4 rasp@64:f4
S vec3 raw 12 x@0:f4 y@4:f4 z@8:f4
S Wound raw 48 n@0:#vec3 d@12:f4 full@16:f4 depth@20:f4 jag@24:f4 healed@28:f4 grey@32:f4 fresh@36:f4 bleed@40:f4 days@44:f4
S Nick raw 40 c@0:#vec3 r@12:f4 r0@16:f4 raw@20:f4 healed@24:f4 grey@28:f4 fresh@32:f4 bleed@36:f4
S Hole raw 32 at@0:#vec3 n@12:#vec3 bleed@24:f4 healed@28:f4
S Limb raw 48 cut@0:f4 stump@4:f4 healed@8:f4 grey@12:f4 fresh@16:f4 bleed@20:f4 days@24:f4 len@28:f4 dirt@32:f4 blood@36:f4 dried@40:f4 sore@44:f4
S Eye raw 16 gone@0:b1 bleed@4:f4 healed@8:f4 hurt@12:f4
S Band raw 24 y@0:f4 h@4:f4 tilt@8:f4 soak@12:f4 days@16:f4 pattern@20:i4
S Dent raw 36 c@0:#vec3 n@12:#vec3 r@24:f4 depth@28:f4 set@32:f4
S Gash raw 56 c@0:#vec3 t@12:#vec3 n@24:#vec3 half@36:f4 depth@40:f4 healed@44:f4 fresh@48:f4 bleed@52:f4
S Toll raw 36 brain@0:f4 daze@4:f4 late@8:f4 worn@12:f4 strain@16:f4 vigor@20:f4 folly@24:f4 untended@28:f4 cause@32:u2
S plague::Health io 100 load:A6,f4 guard:A6,f4 high:A6,f4 skin:A6,f4 had:u1
S Sleeve raw 160 pattern@0:i4 wear@4:f4 dirt@8:f4 wet@12:f4 torn@16:f4 crumple@20:f4 shift@24:f4 loose@28:f4 lost@32:f4 germs@36:A6,f4 holes@60:i4 hole@64:A6,#vec4
S will::Will io 1744 luck:A110,f4 tired:A110,f4
S Tale raw 16 what@0:i1 about@4:i4 charge@8:f4 hops@12:i4
S vec2 raw 8 x@0:f4 y@4:f4
S quat raw 16 x@0:f4 y@4:f4 z@8:f4 w@12:f4
S Loss io 28 stage:i1 path:i1 who:i4 killer:i4 depth:f4 checks:i4 days:i4
S Turf io 40 on:b1 at:#vec3 had:f4 two:b1 other:#vec3 site:i4
S Pact raw 52 kind@0:i1 to@4:i4 ml@8:f4 about@12:i4 what@16:i4 left@20:f4 asked@24:f4 strikes@28:i4 thing@32:i4 at@36:#vec3 reach@48:f4
S Ken raw 48 kind@0:i1 saw@1:b1 id@4:i4 what@8:i4 from@12:i4 n@16:u2 day@20:i4 when@24:f8 at@32:#vec3
S Moment io 96 wound:b1 kind:u1 site:u1 place:u1 with:u1 frames:u1 other:i4 at:u4 weight:f4 pitch:f4 org:#vec3 cast:V#Moment::Cast film:Vu1
S Moment::Cast raw 8 id@0:i4 portrait@4:u2 pad@6:u2
S Portrait io 32 id:i4 film:Vu1
S Actor::Voiced raw 12 what@0:u4 to@4:i4 at@8:u4
S Oath io 16 what:i4 firm:f4 left:f4
S Parcel io 72 in:VP@Actor s:f4 wait:f4 whole:f4 wild:b1 counted:b1 bad:b1 paid:i4 seed:f4
S Tally raw 60 boxes@0:i4 bad@4:i4 recycled@8:i4 returned@12:i4 pay@16:i4 extra@20:i4 fineBox@24:i4 fineCruelty@28:i4 fineTheft@32:i4 fineFilth@36:i4 raise@40:i4 rent@44:i4 audit@48:i4 worth@52:f4 promoted@56:b1
S Carton io 20 lid:f4 tape:f4 label:f4 shut:b1 sealed:b1
S Career io 64 merit:f4 pace:f4 boom:f4 boomTo:f4 boomDays:i4 rank:i4 deputy:i4 rents:i4 chair:u1 wish:u1 off:b1 extra:b1 month:i4 boxes:i4 shipped:i4 pitted:i4 recycled:i4 died:i4 days:i4
S Abroad io 24 a:P@Actor left:i4 back:i4 joy:f4 best:b1
S Listing io 32 seed:u8 pattern:i4 price:i4 own:i4 quality:f4 age:f4 gone:b1 sale:b1
S Gaze raw 12 yaw@0:f4 pitch@4:f4 lens@8:f4
S Stage io 7672 site:i4 actors:VP@Actor bits:V@Bit loose:V@Loose crumbs:V#Crumbs things:V@Thing cages[0]:@Cage cages[1]:@Cage podOpen:b1 age:f4 day:i4 rng:#Rng fluids.patches:V@Patch den:@Stage::Den spider:@Stage::Spider heat_:f4
S Bit io 1304 s:@Severed id:i4 days:f4 restP:#vec3 restQ:#quat
S Severed io 1248 kind:i4 owner:i4 seed:u8 wound:A4,#Wound nick:A6,#Nick dent:A6,#Dent gash:A6,#Gash mouldDef:#vec4 seedF:f4 side:i4 from:f4 armLen:f4 grey:f4 dirt:f4 rot:f4 tint:#vec3 lo:#vec3 hi:#vec3 volume:f4 pattern:i4 sleeve:#Sleeve
S Loose io 216 s:#Sleeve id:i4 owner:i4 seed:u8 restP:#vec3 restQ:#quat
S Crumbs raw 28 p@0:#vec3 ml@12:f4 black@16:b1 food@20:i4 owner@24:i4
S Thing io 72 kind:i1 id:i4 holder:i4 side:i4 owner:i4 rounds:i4 seed:f4 blood:f4 restP:#vec3 restQ:#quat
S Cage io 36 level:i4 door:b1 window:b1 cloth:b1 latched:b1 seat:f4 owner:A2,i4 hoarder:i4
S Patch io 4664 wet:A16,A24,f4 dried:A16,A24,f4 grime:A16,A24,f4
S Stage::Den io 32 state:i4 at:#vec3 deep:f4 days:i4 masked:b1
S Stage::Spider io 104 there:b1 p:#vec3 web:f4 full:f4 friends:Vi4
S Note io 12 id:i4 pattern:i4 goal:u1 hour:u1 minute:u1 back:b1
)~";
